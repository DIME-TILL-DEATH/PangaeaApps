#!/usr/bin/env bash
set -euo pipefail

usage() {
    echo "Usage: $0 <configured-ios-build-directory> [TEAM_ID] [output-directory]" >&2
    echo "TEAM_ID may also be set as PANGAEA_IOS_DEVELOPMENT_TEAM or CMAKE_XCODE_ATTRIBUTE_DEVELOPMENT_TEAM in CMake." >&2
    exit 2
}

[[ $# -ge 1 && $# -le 3 ]] || usage

BUILD_DIR="$1"
TEAM_ID="${2:-${PANGAEA_IOS_DEVELOPMENT_TEAM:-}}"
SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
OUTPUT_DIR="${3:-$SCRIPT_DIR/artifacts}"
SCHEME="Pangaea-mobile"

if [[ ! -d "$BUILD_DIR" ]]; then
    echo "ERROR: Configured iOS build directory not found: $BUILD_DIR" >&2
    exit 2
fi
BUILD_DIR="$(cd "$BUILD_DIR" && pwd)"

if [[ -z "$TEAM_ID" ]]; then
    CACHE_FILE="$BUILD_DIR/CMakeCache.txt"
    if [[ -f "$CACHE_FILE" ]]; then
        # Prefer the dedicated project setting, but also honor CMake's standard
        # Xcode attribute used by Qt Creator for signing configuration.
        TEAM_ID="$(sed -n 's/^PANGAEA_IOS_DEVELOPMENT_TEAM:[^=]*=//p' \
            "$CACHE_FILE" | tail -n 1)"
        if [[ -z "$TEAM_ID" ]]; then
            TEAM_ID="$(sed -n 's/^CMAKE_XCODE_ATTRIBUTE_DEVELOPMENT_TEAM:[^=]*=//p' \
                "$CACHE_FILE" | tail -n 1)"
        fi
    fi
fi
if [[ -z "$TEAM_ID" || ! "$TEAM_ID" =~ ^[A-Z0-9]{10}$ ]]; then
    echo "ERROR: A valid 10-character Apple Developer Team ID is required." >&2
    echo "Set CMAKE_XCODE_ATTRIBUTE_DEVELOPMENT_TEAM in Qt Creator, or use PANGAEA_IOS_DEVELOPMENT_TEAM." >&2
    exit 2
fi

if ! command -v xcodebuild >/dev/null 2>&1; then
    echo "ERROR: xcodebuild is required. Run the Release build on the configured macOS host." >&2
    exit 2
fi

shopt -s nullglob
PROJECTS=("$BUILD_DIR"/*.xcodeproj)
if [[ ${#PROJECTS[@]} -ne 1 ]]; then
    echo "ERROR: Expected exactly one .xcodeproj in $BUILD_DIR; found ${#PROJECTS[@]}." >&2
    echo "Configure the iOS build with the Xcode generator before building Release." >&2
    exit 2
fi
PROJECT_PATH="${PROJECTS[0]}"

mkdir -p "$OUTPUT_DIR"
OUTPUT_DIR="$(cd "$OUTPUT_DIR" && pwd)"
ARCHIVE_PATH="$BUILD_DIR/$SCHEME.xcarchive"
# Keep the nested archive build completely outside the Qt Creator build tree.
# CMake's generated Xcode project may otherwise retain an explicit
# CONFIGURATION_BUILD_DIR pointing at Release-iphoneos, even with a separate
# -derivedDataPath. Xcode can then replace the outer build product with an
# ArchiveIntermediates symlink while the outer build is still running.
#
# Do not override SYMROOT or OBJROOT for the archive action. Recent Xcode
# versions manage ArchiveIntermediates/BuildProductsPath inside DerivedData;
# redirecting these roots can leave the archive's BuildProductsPath missing.
DERIVED_DATA_ROOT="${TMPDIR:-/tmp}"
DERIVED_DATA_PATH="$(mktemp -d "${DERIVED_DATA_ROOT%/}/pangaea-ios-release-derived-data.XXXXXX")"
ARCHIVE_PRODUCTS_DIR="$DERIVED_DATA_PATH/Build/Products/Release-iphoneos"
ARCHIVE_TEMP_DIR="$DERIVED_DATA_PATH/Build/Intermediates.noindex/Pangaea-mobile.build/Release-iphoneos"
mkdir -p "$ARCHIVE_PRODUCTS_DIR" "$ARCHIVE_TEMP_DIR"

run_step() {
    local description="$1"
    shift
    echo "==> $description"
    if "$@"; then
        return 0
    else
        local result=$?
        echo "ERROR: $description failed (exit code $result)." >&2
        exit "$result"
    fi
}

# Use a separate DerivedData directory because this script is launched from the
# app target's POST_BUILD phase. The nested archive must not share build outputs
# with the outer Qt Creator build.
rm -rf "$ARCHIVE_PATH"
run_step "Creating signed App Store archive" \
    env PANGAEA_IOS_RELEASE_ARCHIVE=1 xcodebuild \
        -project "$PROJECT_PATH" \
        -scheme "$SCHEME" \
        -configuration Release \
        -destination 'generic/platform=iOS' \
        -derivedDataPath "$DERIVED_DATA_PATH" \
        -archivePath "$ARCHIVE_PATH" \
        -allowProvisioningUpdates \
        CONFIGURATION_BUILD_DIR="$ARCHIVE_PRODUCTS_DIR" \
        CONFIGURATION_TEMP_DIR="$ARCHIVE_TEMP_DIR" \
        DEVELOPMENT_TEAM="$TEAM_ID" \
        archive

echo "==> Preparing App Store export options"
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
rm -f "$OUTPUT_DIR"/*.ipa
run_step "Exporting App Store IPA" \
    xcodebuild \
        -exportArchive \
        -archivePath "$ARCHIVE_PATH" \
        -exportOptionsPlist "$EXPORT_OPTIONS" \
        -exportPath "$OUTPUT_DIR" \
        -allowProvisioningUpdates

IPA_FILES=("$OUTPUT_DIR"/*.ipa)
if [[ ${#IPA_FILES[@]} -ne 1 ]]; then
    echo "ERROR: Expected exactly one exported IPA in $OUTPUT_DIR; found ${#IPA_FILES[@]}." >&2
    exit 1
fi

run_step "Verifying exported IPA" bash "$SCRIPT_DIR/verify_ipa.sh" "${IPA_FILES[0]}"
echo
echo "App Store IPA is ready for Transporter:"
echo "${IPA_FILES[0]}"
