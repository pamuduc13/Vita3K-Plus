#!/usr/bin/env bash
# Collect the CI artifacts of this run into fixed file names for the "nightly" release, so the
# download links stay the same from one build to the next.
# usage: nightly-collect.sh <downloaded-artifacts-dir> <release-dir>
set -euo pipefail

ARTIFACTS_DIR="${1:?artifacts dir}"
RELEASE_DIR="${2:?release dir}"

mkdir -p "$RELEASE_DIR"
RELEASE_DIR="$(cd "$RELEASE_DIR" && pwd)"
shopt -s nullglob

for dir in "$ARTIFACTS_DIR"/vita3k-*; do
    [[ -d "$dir" ]] || continue
    # artifact names are vita3k-<short sha>-<platform>
    name="$(basename "$dir")"
    platform="${name#vita3k-}"
    platform="${platform#*-}"

    case "$platform" in
        android)
            if [[ -f "$dir/app.apk" ]]; then
                cp "$dir/app.apk" "$RELEASE_DIR/Vita3K-Plus-android.apk"
            fi
            if [[ -f "$dir/app-x86_64.apk" ]]; then
                cp "$dir/app-x86_64.apk" "$RELEASE_DIR/Vita3K-Plus-android-x86_64-emulator.apk"
            fi
            ;;
        windows-*)
            if [[ -d "$dir/bin" ]]; then
                (cd "$dir/bin" && zip -q -r "$RELEASE_DIR/Vita3K-Plus-$platform.zip" .)
            fi
            ;;
        macos-*)
            for file in "$dir"/*.dmg; do
                cp "$file" "$RELEASE_DIR/Vita3K-Plus-$platform.dmg"
            done
            ;;
        linux-*)
            for file in "$dir"/*.AppImage; do
                cp "$file" "$RELEASE_DIR/Vita3K-Plus-$platform.AppImage"
            done
            ;;
        *)
            echo "Skipping unknown artifact $name"
            ;;
    esac
done

ls -la "$RELEASE_DIR"
