#!/bin/bash
set -euo pipefail

APP_PATH="${1:-}"
IDENTITY="${2:-}"
APP_ENTITLEMENTS="${3:-}"
HELPER_ENTITLEMENTS="${4:-}"

if [[ -z "$APP_PATH" || -z "$IDENTITY" || -z "$APP_ENTITLEMENTS" || -z "$HELPER_ENTITLEMENTS" ]]; then
    echo "Usage: $0 <App.app> <Apple-Distribution-identity> <app-entitlements.plist> <helper-entitlements.plist>" >&2
    exit 2
fi

CONTENTS="$APP_PATH/Contents"
INFO_PLIST="$CONTENTS/Info.plist"
HELPER="$CONTENTS/MacOS/IrConverter"
if [[ ! -d "$APP_PATH" || ! -f "$INFO_PLIST" || ! -f "$HELPER" || ! -f "$APP_ENTITLEMENTS" || ! -f "$HELPER_ENTITLEMENTS" ]]; then
    echo "FAIL: app bundle, helper, Info.plist, or entitlements file is missing" >&2
    exit 1
fi

MAIN_EXECUTABLE=$(/usr/libexec/PlistBuddy -c "Print :CFBundleExecutable" "$INFO_PLIST")
MAIN_BINARY="$CONTENTS/MacOS/$MAIN_EXECUTABLE"
if [[ ! -f "$MAIN_BINARY" ]]; then
    echo "FAIL: main executable not found: $MAIN_BINARY" >&2
    exit 1
fi

# Sign nested code bundles from the deepest level outward. Do not pass
# entitlements to frameworks or library bundles. Avoid grouped find predicates:
# the macOS/BSD find implementation used on the release host rejects the
# generated empty grouping expression. Filter candidate paths in the shell.
while IFS= read -r -d '' candidate; do
    [[ -d "$candidate" || -L "$candidate" ]] || continue
    case "$candidate" in
        *.framework|*.bundle|*.app|*.appex|*.xpc|*.plugin)
            codesign --force --sign "$IDENTITY" "$candidate"
            ;;
    esac
done < <(find "$CONTENTS" -depth -print0)

is_inside_code_bundle() {
    local candidate="$1"
    local relative="${candidate#"$CONTENTS"/}"
    local current="$CONTENTS"
    local -a parts
    IFS='/' read -r -a parts <<< "$relative"
    local i
    for ((i = 0; i < ${#parts[@]} - 1; ++i)); do
        current="$current/${parts[$i]}"
        case "${parts[$i]}" in
            *.framework|*.bundle|*.app|*.appex|*.xpc|*.plugin) return 0 ;;
        esac
    done
    return 1
}

# Sign loose Mach-O code (for example Qt plugins and helper tools) that is
# not already covered by signing one of the nested code bundles.
while IFS= read -r -d '' code_file; do
    [[ "$code_file" == "$HELPER" || "$code_file" == "$MAIN_BINARY" ]] && continue
    is_inside_code_bundle "$code_file" && continue
    if file -b "$code_file" | grep -q 'Mach-O'; then
        codesign --force --sign "$IDENTITY" "$code_file"
    fi
done < <(find "$CONTENTS" -type f -print0)

# The helper is a child process and deliberately has different entitlements
# from the main app. Sign it explicitly, then sign the outer app last.
codesign --force --sign "$IDENTITY" \
    --identifier "com.amtelectronics.irconverter" \
    --entitlements "$HELPER_ENTITLEMENTS" "$HELPER"
codesign --force --sign "$IDENTITY" \
    --entitlements "$APP_ENTITLEMENTS" "$APP_PATH"

codesign --verify --deep --strict "$APP_PATH"
echo "sign_appstore_bundle: OK ($APP_PATH)"
