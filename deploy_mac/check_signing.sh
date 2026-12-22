#!/bin/bash
# Verify the Pangaea application bundle and its main executable.
set -u

APP="${1:-}"
MODE="${2:-}"
MAIN="$APP/Contents/MacOS/$(/usr/libexec/PlistBuddy -c 'Print :CFBundleExecutable' "$APP/Contents/Info.plist" 2>/dev/null)"

if [ ! -d "$APP" ] || [ ! -f "$MAIN" ] || { [ "$MODE" != appstore ] && [ "$MODE" != standalone ]; }; then
    echo "usage: $0 <Pangaea-desktop.app> <appstore|standalone>" >&2
    exit 2
fi

fail=0
ents() { codesign -d --entitlements :- "$1" 2>/dev/null; }
bad() { echo "FAIL: $*" >&2; fail=1; }

if [ -e "$APP/Contents/MacOS/IrConverter" ]; then
    bad "obsolete IrConverter helper executable is present"
fi

if ! codesign --verify --deep --strict "$APP" 2>/dev/null; then
    bad "application bundle signature verification failed"
fi

for f in "$APP" "$MAIN"; do
    details=$(codesign -dv --verbose=4 "$f" 2>&1)
    if [ "$MODE" = appstore ]; then
        echo "$details" | grep -q 'Authority=Apple Distribution:'             || bad "Apple Distribution identity missing: $f"
    else
        echo "$details" | grep -q 'Authority=Developer ID Application:'             || bad "Developer ID Application identity missing: $f"
        echo "$details" | grep -q 'flags=.*runtime'             || bad "Hardened Runtime missing: $f"
    fi
done

if [ "$MODE" = appstore ]; then
    mainEntitlements=$(ents "$MAIN")
    echo "$mainEntitlements" | grep -q 'com.apple.security.app-sandbox'         || bad "main executable is not sandboxed"
    echo "$mainEntitlements" | grep -q 'com.apple.security.inherit'         && bad "main executable must not inherit the App Sandbox"
fi

if [ "$fail" -ne 0 ]; then
    echo "check_signing ($MODE): FAILED" >&2
    exit 1
fi

echo "check_signing ($MODE): OK"
