#!/usr/bin/env bash
set -euo pipefail

OUTPUT_DIR="${1:-}"
if [[ -z "$OUTPUT_DIR" ]]; then
    echo "Usage: $0 <output-dir>" >&2
    exit 1
fi

mkdir -p android/app/assets
rm -rf android/app/assets/data android/app/assets/shaders-builtin
cp -r data android/app/assets/data
cp -r vita3k/shaders-builtin android/app/assets/shaders-builtin

chmod +x android/gradlew

if [[ -e "${SIGNING_STORE_PATH:-}" ]]; then
    BUILD_TYPE="Release"
else
    BUILD_TYPE="Reldebug"
fi

pushd android > /dev/null
./gradlew --stacktrace ":app:assemble${BUILD_TYPE}"
popd > /dev/null

APK_PATH="android/app/build/outputs/apk/${BUILD_TYPE,,}/app-${BUILD_TYPE,,}.apk"
mkdir -p "$OUTPUT_DIR"
cp "$APK_PATH" "$OUTPUT_DIR/app.apk"

# x86_64-only copy for MuMu and other x86_64 Android emulators. Given both ABIs they often
# install the arm64 libraries and run them through their ARM translator, which is slow and
# crashes Vita3K. It is signed with the same key as app.apk, so one can update the other.
make_x86_64_apk() {
    local input="$1" output="$2"
    local sdk_root="${ANDROID_HOME:-${ANDROID_SDK_ROOT:-}}"
    local build_tools
    build_tools="$(ls -d "$sdk_root"/build-tools/* 2> /dev/null | sort -V | tail -n 1)"
    [[ -n "$build_tools" ]] || return 1

    local tmp
    tmp="$(mktemp -d)" || return 1
    cp "$input" "$tmp/full.apk" || return 1
    # drop the arm64 libraries and any v1 signature files (zip exits 12 if some pattern has no match)
    zip -q -d "$tmp/full.apk" 'lib/arm64-v8a/*' 'META-INF/*.SF' 'META-INF/*.RSA' 'META-INF/*.EC' 'META-INF/MANIFEST.MF'
    case $? in 0 | 12) ;; *) return 1 ;; esac
    unzip -l "$tmp/full.apk" > "$tmp/list.txt" || return 1
    grep -q 'lib/x86_64/libVita3K.so' "$tmp/list.txt" || return 1
    "$build_tools/zipalign" -f -p 4 "$tmp/full.apk" "$tmp/aligned.apk" || return 1

    if [[ -e "${SIGNING_STORE_PATH:-}" ]]; then
        "$build_tools/apksigner" sign --ks "$SIGNING_STORE_PATH" --ks-key-alias "$SIGNING_KEY_ALIAS" \
            --ks-pass env:SIGNING_STORE_PASSWORD --key-pass env:SIGNING_KEY_PASSWORD \
            --out "$output" "$tmp/aligned.apk" || return 1
    else
        # Reldebug builds are signed with the Gradle debug key
        "$build_tools/apksigner" sign --ks "$HOME/.android/debug.keystore" --ks-key-alias androiddebugkey \
            --ks-pass pass:android --key-pass pass:android \
            --out "$output" "$tmp/aligned.apk" || return 1
    fi
    rm -f "$output.idsig"
    rm -rf "$tmp"
}

if ! make_x86_64_apk "$APK_PATH" "$OUTPUT_DIR/app-x86_64.apk"; then
    echo "warning: could not create the x86_64-only APK, only app.apk is available" >&2
    rm -f "$OUTPUT_DIR/app-x86_64.apk"
fi
