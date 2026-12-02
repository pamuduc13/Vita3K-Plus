#pragma once

#include <http/state.h>
#include <util/log.h>

#include <cstdint>
#include <regex>

namespace net_utils {

enum SceHttpMethods {
    SCE_HTTP_METHOD_GET,
    SCE_HTTP_METHOD_POST,
    SCE_HTTP_METHOD_HEAD,
    SCE_HTTP_METHOD_OPTIONS,
    SCE_HTTP_METHOD_PUT,
    SCE_HTTP_METHOD_DELETE,
    SCE_HTTP_METHOD_TRACE,
    SCE_HTTP_METHOD_CONNECT,
};

// https://username:password@lttstore.com:727/wysi/cookie.php?pog=gers#extremeexploit
struct parsedUrl {
    std::string scheme; // https
    std::string username; // username
    std::string password; // password
    std::string hostname; // lttstore.com
    std::string port; // 727
    std::string path; // /wysi/cookie.php
    std::string query; // ?pog=gers
    std::string fragment; // #extremeexploit
    bool invalid = false;
};

struct AssignedAddr {
    std::string name; // Name of the interface
    std::string addr; // Assigned address
    std::string netMask; // Network mask
};
std::string get_web_response(const std::string &url);
std::string get_web_regex_result(const std::string &url, const std::regex &regex);

SceHttpErrorCode parse_url(const std::string &url, parsedUrl &out);
const char *int_method_to_char(const int n);
int char_method_to_int(const char *srcUrl);
std::string constructHeaders(const HeadersMapType &headers);
bool parseStatusLine(const std::string &line, std::string &httpVer, int &statusCode, std::string &reason);
bool parseHeaders(std::string &headersRaw, HeadersMapType &headersOut);
bool parseResponse(const std::string &response, SceRequestResponse &reqres);

bool socketSetBlocking(int sockfd, bool blocking);

std::vector<AssignedAddr> get_all_assigned_addrs();
AssignedAddr get_selected_assigned_addr(int32_t &outIndex);
void init_address(int32_t &outIndex, uint32_t &netAddr, uint32_t &broadcastAddr, uint32_t *outNetMask = nullptr, bool *outIsVirtualLan = nullptr);

// True for virtual-LAN/VPN adapters (ZeroTier, Tailscale, Radmin, Hamachi, Android VpnService tun, ...)
// where subnet broadcasts are often not delivered to other peers.
bool is_virtual_lan_adapter(const std::string &name);

// Returns every host address (network byte order) of the subnet, excluding selfAddr,
// the network and broadcast addresses. Subnets larger than /24 are limited to the /24 containing selfAddr.
std::vector<uint32_t> get_subnet_unicast_targets(uint32_t selfAddr, uint32_t netMask);

// Parses the "adhoc-peers" setting: IPv4 addresses separated by commas, semicolons or whitespace.
// Returns them in network byte order, without duplicates; invalid entries are skipped.
std::vector<uint32_t> parse_peer_addresses(const std::string &text);

} // namespace net_utils
