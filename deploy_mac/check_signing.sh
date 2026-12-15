#!/bin/bash
# Verify Pangaea and its embedded IrConverter executable.
# App Store helper policy mirrors EgoApp's WavConverter helper.
set -u
APP="${1:-}"
MODE="${2:-}"
MAIN="$APP/Contents/MacOS/$(/usr/libexec/PlistBuddy -c 'Print :CFBundleExecutable' "$APP/Contents/Info.plist" 2>/dev/null)"
HELPER="$APP/Contents/MacOS/IrConverter"
if [ ! -d "$APP" ] || [ ! -f "$MAIN" ] || [ ! -f "$HELPER" ] || { [ "$MODE" != appstore ] && [ "$MODE" != standalone ]; }; then
    echo "usage: $0 <Pangaea-desktop.app> <appstore|standalone>" >&2; exit 2
fi
fail=0
ents() { codesign -d --entitlements :- "$1" 2>/dev/null; }
bad() { echo "FAIL: $*" >&2; fail=1; }
if [ "$MODE" = appstore ]; then
    for f in "$MAIN" "$HELPER"; do
        details=$(codesign -dv --verbose=4 "$f" 2>&1)
        echo "$details" | grep -q 'Authority=Apple Distribution:' || bad "Apple Distribution identity missing: $f"
    done
    ents "$MAIN" | grep -q 'com.apple.security.app-sandbox' || bad "main executable is not sandboxed"
    ents "$MAIN" | grep -q 'com.apple.security.inherit' && bad "main executable must not inherit the App Sandbox"
    ents "$HELPER" | grep -q 'com.apple.security.app-sandbox' || bad "IrConverter lacks App Sandbox entitlement"
    ents "$HELPER" | grep -q 'com.apple.security.inherit' || bad "IrConverter lacks App Sandbox inheritance"
    # grep -c counts matching lines, not matching tags. codesign may emit
    # multiple plist key tags on one line, so count each occurrence instead.
    n=$(ents "$HELPER" | grep -o '<key>' | wc -l | tr -d '[:space:]')
    [ "$n" -eq 2 ] || bad "IrConverter has $n entitlements, expected exactly 2"
else
    for f in "$MAIN" "$HELPER"; do
        details=$(codesign -dv --verbose=4 "$f" 2>&1)
        echo "$details" | grep -q 'Authority=Developer ID Application:' || bad "Developer ID Application identity missing: $f"
        echo "$details" | grep -q 'flags=.*runtime' || bad "Hardened Runtime missing: $f"
    done
fi
if [ "$fail" -ne 0 ]; then echo "check_signing ($MODE): FAILED" >&2; exit 1; fi
echo "check_signing ($MODE): OK"
