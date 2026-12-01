#!/usr/bin/env bash
set -euo pipefail

# Prefer Xcode 16.2, then the newest Xcode 16.x on the runner image, otherwise keep the default one.
# Hard-selecting a version that the macos-latest image no longer ships makes the whole job fail.
xcode_app=""
if [[ -d /Applications/Xcode_16.2.app ]]; then
    xcode_app=/Applications/Xcode_16.2.app
else
    xcode_app="$(ls -d /Applications/Xcode_16*.app 2>/dev/null | sort -V | tail -n 1 || true)"
fi
if [[ -n "$xcode_app" ]]; then
    sudo xcode-select -s "$xcode_app/Contents/Developer"
fi
echo "Using Xcode: $(xcode-select -p)"
xcodebuild -version

brew install ccache create-dmg
echo "$(brew --prefix ccache)/libexec" >> "$GITHUB_PATH"
ccache --set-config=compiler_check=content
