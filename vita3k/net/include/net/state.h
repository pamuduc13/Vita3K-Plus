// Vita3K emulator project
// Copyright (C) 2026 Vita3K team
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation; either version 2 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License along
// with this program; if not, write to the Free Software Foundation, Inc.,
// 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.

#pragma once

#include <net/epoll.h>
#include <net/socket.h>
#include <net/types.h>

#include <array>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <map>
#include <mutex>
#include <thread>

typedef std::map<int, SocketPtr> NetSockets;
typedef std::map<int, EpollPtr> NetEpolls;

struct NetState {
    bool inited = false;
    int next_id = 0;
    NetSockets socks;
    int next_epoll_id = 0;
    NetEpolls epolls;
    int state = -1;
    int resolver_id = 0;
    int current_addr_index = 0;
    uint32_t broadcastAddr = 0xFFFFFFFF;
    uint32_t netAddr = 0xFFFFFFFF;
    uint32_t netMask = 0xFFFFFFFF;
    // Selected adhoc adapter is a virtual LAN (ZeroTier/VPN): also send broadcasts as unicast to peers
    bool virtualLan = false;

    void abort_all();
    void deinit();
};

struct NetCtlState {
    std::array<SceNetCtlCallback, 8> adhocCallbacks;
    std::array<SceNetCtlCallback, 8> callbacks;
    std::vector<SceNetCtlAdhocPeerInfo> adhocPeers;
    // Virtual LAN: addresses we heard from (game traffic, peer lists from other players) that are not
    // confirmed peers yet. The adhoc thread sends them our peer info so they can add us too.
    // Value: when the address was last heard of.
    std::map<uint32_t, std::chrono::steady_clock::time_point> adhocCandidates;
    bool inited = false;
    std::thread adhocThread;
    std::atomic<bool> adhocCondVarReady = false;
    std::condition_variable adhocCondVar;
    SceNetCtlState adhocState = SCE_NET_CTL_STATE_DISCONNECTED;
    SceNetCtlEventType adhocEvent = SCE_NET_CTL_EVENT_TYPE_NONE;
    SceNetCtlEventType lastNotifiedAdhocEvent = SCE_NET_CTL_EVENT_TYPE_NONE;
    std::atomic<bool> adhocThreadRun = false;
    std::mutex mutex;

    void deinit() {
        {
            const std::lock_guard<std::mutex> lock(mutex);
            adhocThreadRun = false;
            adhocCondVarReady = false;
        }
        adhocCondVar.notify_all();
        if (adhocThread.joinable())
            adhocThread.join();

        adhocCallbacks.fill({ 0, 0 });
        callbacks.fill({ 0, 0 });
        adhocPeers.clear();
        adhocCandidates.clear();
        adhocState = SCE_NET_CTL_STATE_DISCONNECTED;
        adhocEvent = SCE_NET_CTL_EVENT_TYPE_NONE;
        lastNotifiedAdhocEvent = SCE_NET_CTL_EVENT_TYPE_NONE;
        inited = false;
    }

    ~NetCtlState() {
        deinit();
    }
};
