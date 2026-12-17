#!/usr/bin/env bash
set -euo pipefail

if [[ $# -lt 2 || $# -gt 3 ]]; then
    echo "Usage: $0 /path/to/App.xcarchive /path/to/export-directory [TEAM_ID]" >&2
    echo "Set PANGAEA_IOS_DEVELOPMENT_TEAM or pass TEAM_ID as the third argument." >&2
    exit 2
fi

ARCHIVE_PATH="$1"
EXPORT_DIR="$2"
TEAM_ID="${3:-${PANGAEA_IOS_DEVELOPMENT_TEAM:-}}"

if [[ ! -d "$ARCHIVE_PATH" ]]; then
    echo "Xcode archive not found: $ARCHIVE_PATH" >&2
    exit 2
fi

if [[ -z "$TEAM_ID" || ! "$TEAM_ID" =~ ^[A-Z0-9]{10}$ ]]; then
    echo "A valid 10-character Apple Developer Team ID is required." >&2
    exit 2
fi

if ! command -v xcodebuild >/dev/null 2>&1; then
    echo "Required Apple tool not found: xcodebuild" >&2
    exit 2
fi

ARCHIVE_PATH="$(cd "$(dirname "$ARCHIVE_PATH")" && pwd)/$(basename "$ARCHIVE_PATH")"
mkdir -p "$EXPORT_DIR"
EXPORT_DIR="$(cd "$EXPORT_DIR" && pwd)"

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

echo "Exporting App Store IPA from: $ARCHIVE_PATH"
xcodebuild -quiet \
    -exportArchive \
    -archivePath "$ARCHIVE_PATH" \
    -exportOptionsPlist "$EXPORT_OPTIONS" \
    -exportPath "$EXPORT_DIR" \
    -allowProvisioningUpdates

shopt -s nullglob
IPA_FILES=("$EXPORT_DIR"/*.ipa)
if [[ ${#IPA_FILES[@]} -ne 1 ]]; then
    echo "Expected exactly one exported IPA in $EXPORT_DIR; found ${#IPA_FILES[@]}." >&2
    exit 1
fi

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
bash "$SCRIPT_DIR/verify_ipa.sh" "${IPA_FILES[0]}"
