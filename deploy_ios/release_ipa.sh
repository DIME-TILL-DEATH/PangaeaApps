#!/usr/bin/env bash
set -euo pipefail

usage() {
    echo "Usage: $0 <configured-ios-build-directory> [TEAM_ID] [output-directory]" >&2
    echo "TEAM_ID may also be set as PANGAEA_IOS_DEVELOPMENT_TEAM." >&2
    exit 2
}

[[ $# -ge 1 && $# -le 3 ]] || usage

BUILD_DIR="$1"
TEAM_ID="${2:-${PANGAEA_IOS_DEVELOPMENT_TEAM:-}}"
SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
REPO_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"
OUTPUT_DIR="${3:-$SCRIPT_DIR/artifacts}"
SCHEME="Pangaea-mobile"

if [[ ! -d "$BUILD_DIR" ]]; then
    echo "Configured iOS build directory not found: $BUILD_DIR" >&2
    exit 2
fi
BUILD_DIR="$(cd "$BUILD_DIR" && pwd)"

if [[ -z "$TEAM_ID" ]]; then
    CACHE_FILE="$BUILD_DIR/CMakeCache.txt"
    if [[ -f "$CACHE_FILE" ]]; then
        TEAM_ID="$(sed -n 's/^PANGAEA_IOS_DEVELOPMENT_TEAM:STRING=//p' "$CACHE_FILE" | tail -n 1)"
    fi
fi
if [[ -z "$TEAM_ID" || ! "$TEAM_ID" =~ ^[A-Z0-9]{10}$ ]]; then
    echo "A valid 10-character Apple Developer Team ID is required." >&2
    echo "Pass it as argument 2, set PANGAEA_IOS_DEVELOPMENT_TEAM, or configure the CMake cache." >&2
    exit 2
fi

if ! command -v xcodebuild >/dev/null 2>&1; then
    echo "xcodebuild is required. Run this command on the configured macOS build host." >&2
    exit 2
fi

shopt -s nullglob
PROJECTS=("$BUILD_DIR"/*.xcodeproj)
if [[ ${#PROJECTS[@]} -ne 1 ]]; then
    echo "Expected exactly one .xcodeproj in $BUILD_DIR; found ${#PROJECTS[@]}." >&2
    echo "Configure the iOS build with the Xcode generator before running this script." >&2
    exit 2
fi
PROJECT_PATH="${PROJECTS[0]}"

mkdir -p "$OUTPUT_DIR"
OUTPUT_DIR="$(cd "$OUTPUT_DIR" && pwd)"
ARCHIVE_PATH="$BUILD_DIR/$SCHEME.xcarchive"
EXPORT_DIR="$OUTPUT_DIR"

echo "==> Creating signed App Store archive"
xcodebuild \
    -project "$PROJECT_PATH" \
    -scheme "$SCHEME" \
    -configuration Release \
    -destination 'generic/platform=iOS' \
    -archivePath "$ARCHIVE_PATH" \
    -allowProvisioningUpdates \
    DEVELOPMENT_TEAM="$TEAM_ID" \
    archive

echo "==> Exporting App Store IPA"
TMP_DIR="$(mktemp -d)"
trap 'rm -rf "$TMP_DIR"' EXIT
EXPORT_OPTIONS="$TMP_DIR/ExportOptions.plist"
cat > "$EXPORT_OPTIONS" <<EOF
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
    <key>method</key>
    <string>app-store-connect</string>
    <key>destination</key>
    <string>export</string>
    <key>signingStyle</key>
    <string>automatic</string>
    <key>teamID</key>
    <string>$TEAM_ID</string>
    <key>stripSwiftSymbols</key>
    <true/>
    <key>uploadSymbols</key>
    <true/>
</dict>
</plist>
EOF

# Remove only stale IPA outputs so the exactly-one-artifact check is meaningful.
rm -f "$EXPORT_DIR"/*.ipa
xcodebuild \
    -exportArchive \
    -archivePath "$ARCHIVE_PATH" \
    -exportOptionsPlist "$EXPORT_OPTIONS" \
    -exportPath "$EXPORT_DIR" \
    -allowProvisioningUpdates

IPA_FILES=("$EXPORT_DIR"/*.ipa)
if [[ ${#IPA_FILES[@]} -ne 1 ]]; then
    echo "Expected exactly one exported IPA in $EXPORT_DIR; found ${#IPA_FILES[@]}." >&2
    exit 1
fi

echo "==> Verifying exported IPA"
bash "$SCRIPT_DIR/verify_ipa.sh" "${IPA_FILES[0]}"
echo
echo "App Store IPA is ready for Transporter:"
echo "${IPA_FILES[0]}"
