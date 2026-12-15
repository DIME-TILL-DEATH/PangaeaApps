#!/bin/bash
# Verify the main app and its separately launched IrConverter nested app.
set -u
APP="${1:-}"; MODE="${2:-}"; HELPER="$APP/Contents/Helpers/IrConverter.app"
if [ ! -d "$APP" ] || [ ! -d "$HELPER" ] || { [ "$MODE" != appstore ] && [ "$MODE" != standalone ]; }; then
    echo "usage: $0 <Pangaea-desktop.app> <appstore|standalone>" >&2; exit 2
fi
fail=0
for bundle in "$APP" "$HELPER"; do
    if ! codesign --verify --deep --strict --verbose=2 "$bundle"; then
        echo "FAIL: invalid code signature: $bundle" >&2; fail=1; continue
    fi
    details=$(codesign -dv --verbose=4 "$bundle" 2>&1)
    entitlements=$(codesign -d --entitlements :- "$bundle" 2>/dev/null)
    if [ "$MODE" = appstore ]; then
        echo "$details" | grep -q 'Authority=Apple Distribution:' || { echo "FAIL: Apple Distribution identity missing: $bundle" >&2; fail=1; }
        echo "$entitlements" | grep -q 'com.apple.security.app-sandbox' || { echo "FAIL: App Sandbox entitlement missing: $bundle" >&2; fail=1; }
    else
        echo "$details" | grep -q 'Authority=Developer ID Application:' || { echo "FAIL: Developer ID Application identity missing: $bundle" >&2; fail=1; }
        echo "$details" | grep -q 'flags=.*runtime' || { echo "FAIL: Hardened Runtime missing: $bundle" >&2; fail=1; }
    fi
done
if [ "$fail" -ne 0 ]; then echo "check_signing ($MODE): FAILED" >&2; exit 1; fi
echo "check_signing ($MODE): OK"
