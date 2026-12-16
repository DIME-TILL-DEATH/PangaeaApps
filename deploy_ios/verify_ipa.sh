#!/usr/bin/env bash
set -euo pipefail

if [[ $# -ne 1 || ! -f "$1" ]]; then
    echo "Usage: bash $0 /path/to/AppStore-export.ipa" >&2
    exit 2
fi

IPA_PATH="$(cd "$(dirname "$1")" && pwd)/$(basename "$1")"
for tool in codesign lipo plutil unzip grep sed; do
    if ! command -v "$tool" >/dev/null 2>&1; then
        echo "Required Apple tool not found: $tool" >&2
        exit 2
    fi
done

TMP_DIR="$(mktemp -d)"
trap 'rm -rf "$TMP_DIR"' EXIT

if ! unzip -q "$IPA_PATH" -d "$TMP_DIR"; then
    echo "Unable to unpack IPA: $IPA_PATH" >&2
    exit 1
fi

shopt -s nullglob
APP_BUNDLES=("$TMP_DIR"/Payload/*.app)
if [[ \${#APP_BUNDLES[@]} -ne 1 || ! -d "\${APP_BUNDLES[0]}" ]]; then
    echo "Expected exactly one app bundle under Payload/." >&2
    exit 1
fi

APP_PATH="\${APP_BUNDLES[0]}"
INFO_PLIST="$APP_PATH/Info.plist"
if [[ ! -f "$INFO_PLIST" ]] || ! plutil -lint "$INFO_PLIST"; then
    echo "The exported app has no valid Info.plist." >&2
    exit 1
fi

BUNDLE_ID="$(/usr/libexec/PlistBuddy -c 'Print :CFBundleIdentifier' "$INFO_PLIST")"
if [[ "$BUNDLE_ID" != "com.amtelectronics.pangaea" ]]; then
    echo "Unexpected bundle identifier: $BUNDLE_ID" >&2
    exit 1
fi

EXECUTABLE_NAME="$(/usr/libexec/PlistBuddy -c 'Print :CFBundleExecutable' "$INFO_PLIST")"
EXECUTABLE_PATH="$APP_PATH/$EXECUTABLE_NAME"
if [[ ! -f "$EXECUTABLE_PATH" ]]; then
    echo "App executable not found: $EXECUTABLE_PATH" >&2
    exit 1
fi

ARCHS="$(lipo -archs "$EXECUTABLE_PATH")"
if [[ " $ARCHS " != *" arm64 "* ]]; then
    echo "The app executable is missing the required arm64 device architecture: $ARCHS" >&2
    exit 1
fi

SIGNATURE_LOG="$TMP_DIR/codesign.txt"
if ! codesign --verify --deep --strict --verbose=2 "$APP_PATH" >"$SIGNATURE_LOG" 2>&1; then
    cat "$SIGNATURE_LOG" >&2
    echo "Code-signature verification failed." >&2
    exit 1
fi

SIGNATURE_DETAILS="$(codesign -dv --verbose=4 "$APP_PATH" 2>&1 || true)"
TEAM_ID="$(printf '%s\n' "$SIGNATURE_DETAILS" | sed -n 's/^TeamIdentifier=//p' | head -n 1)"
if [[ -z "$TEAM_ID" || "$TEAM_ID" == "not set" ]]; then
    echo "The exported app does not have a valid Apple TeamIdentifier." >&2
    exit 1
fi

echo "IPA structure and app Info.plist verified."
echo "Bundle identifier: $BUNDLE_ID"
echo "Executable architectures: $ARCHS"
echo "Apple Team ID: $TEAM_ID"
echo "Code signature: valid"
echo "Artifact: $IPA_PATH"
