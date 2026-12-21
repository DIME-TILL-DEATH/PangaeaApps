#!/bin/bash
set -euo pipefail

APP_PATH="${1:-}"
EXPECTED_SHORT_VERSION="${2:-}"
EXPECTED_BUNDLE_VERSION="${3:-}"

if [[ -z "$APP_PATH" || -z "$EXPECTED_SHORT_VERSION" || -z "$EXPECTED_BUNDLE_VERSION" ]]; then
    echo "Usage: $0 <App.app> <expected-short-version> <expected-bundle-version>" >&2
    exit 2
fi

INFO_PLIST="$APP_PATH/Contents/Info.plist"
if [[ ! -d "$APP_PATH" || ! -f "$INFO_PLIST" ]]; then
    echo "FAIL: app bundle or Info.plist not found: $APP_PATH" >&2
    exit 1
fi

ACTUAL_SHORT_VERSION=$(/usr/libexec/PlistBuddy -c "Print :CFBundleShortVersionString" "$INFO_PLIST")
ACTUAL_BUNDLE_VERSION=$(/usr/libexec/PlistBuddy -c "Print :CFBundleVersion" "$INFO_PLIST")

if [[ "$ACTUAL_SHORT_VERSION" != "$EXPECTED_SHORT_VERSION" ]]; then
    echo "FAIL: CFBundleShortVersionString is '$ACTUAL_SHORT_VERSION'; expected '$EXPECTED_SHORT_VERSION'" >&2
    exit 1
fi
if [[ "$ACTUAL_BUNDLE_VERSION" != "$EXPECTED_BUNDLE_VERSION" ]]; then
    echo "FAIL: CFBundleVersion is '$ACTUAL_BUNDLE_VERSION'; expected '$EXPECTED_BUNDLE_VERSION'" >&2
    exit 1
fi

echo "verify_bundle_version: OK ($ACTUAL_SHORT_VERSION / $ACTUAL_BUNDLE_VERSION)"
