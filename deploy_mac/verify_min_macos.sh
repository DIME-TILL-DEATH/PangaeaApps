#!/bin/bash
# Usage: verify_min_macos.sh <Bundle.app> <minimum-macos, e.g. 11.0>
# Check nested app Info.plists and every Mach-O load command in the bundle.
# Compatible with the stock macOS bash 3.2.
set -u

APP="${1:-}"
MIN="${2:-}"
if [ -z "$APP" ] || [ -z "$MIN" ] || [ ! -d "$APP" ]; then
    echo "usage: $0 <Bundle.app> <minimum-macos>" >&2
    exit 2
fi

ver_gt() {
    awk -v a="$1" -v b="$2" 'BEGIN {
        n = split(a, x, "."); m = split(b, y, ".");
        k = (n > m) ? n : m;
        for (i = 1; i <= k; i++) {
            xi = (x[i] == "") ? 0 : x[i] + 0;
            yi = (y[i] == "") ? 0 : y[i] + 0;
            if (xi > yi) exit 0;
            if (xi < yi) exit 1;
        }
        exit 1
    }'
}

fail=0
checked=0
while IFS= read -r plist; do
    version=$(/usr/libexec/PlistBuddy -c "Print :LSMinimumSystemVersion" "$plist" 2>/dev/null)
    if [ -z "$version" ]; then
        echo "WARN: LSMinimumSystemVersion is absent: $plist"
    elif ver_gt "$version" "$MIN"; then
        echo "FAIL: LSMinimumSystemVersion=$version (> $MIN): $plist"
        fail=1
    fi
done < <(find "$APP" -path '*.app/Contents/Info.plist')

while IFS= read -r -d '' f; do
    case "$f" in
        *.qml|*.png|*.svg|*.pdf|*.qm|*.json|*.plist|*.icns|*.js|*.txt|*.metainfo|*.qmltypes|*.mjs) continue ;;
    esac
    file -b "$f" | grep -q 'Mach-O' || continue
    checked=$((checked + 1))
    while IFS= read -r version; do
        if ver_gt "$version" "$MIN"; then
            echo "FAIL: requires macOS $version (> $MIN): $f"
            fail=1
        fi
    done < <(otool -l "$f" 2>/dev/null | awk '
        /^Load command/ { mode = "" }
        /cmd LC_BUILD_VERSION/ { mode = "build" }
        /cmd LC_VERSION_MIN_MACOSX/ { mode = "legacy" }
        mode == "build" && $1 == "minos" { print $2 }
        mode == "legacy" && $1 == "version" { print $2 }
    ')
done < <(find "$APP" -type f -print0)

echo "verify_min_macos: inspected $checked Mach-O files against macOS $MIN"
if [ "$fail" -ne 0 ]; then
    echo "verify_min_macos: FAILED" >&2
    exit 1
fi
echo "verify_min_macos: OK"
