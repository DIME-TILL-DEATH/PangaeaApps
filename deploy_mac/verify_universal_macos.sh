#!/bin/bash
# Usage: verify_universal_macos.sh <Bundle.app> <path-to-lipo>
# Fail if any Mach-O file in the bundle does not contain both arm64 and x86_64.
# Compatible with the stock macOS bash 3.2.
set -u

APP="${1:-}"
LIPO="${2:-}"
if [ -z "$APP" ] || [ -z "$LIPO" ] || [ ! -d "$APP" ] || [ ! -x "$LIPO" ]; then
    echo "usage: $0 <Bundle.app> <path-to-lipo>" >&2
    exit 2
fi

fail=0
checked=0
while IFS= read -r -d '' f; do
    if ! file -b "$f" | grep -q 'Mach-O'; then
        continue
    fi

    checked=$((checked + 1))
    if ! archs=$("$LIPO" -archs "$f" 2>/dev/null); then
        echo "FAIL: cannot inspect Mach-O architectures: $f" >&2
        fail=1
        continue
    fi

    case " $archs " in
        *" arm64 "*) ;;
        *) echo "FAIL: arm64 missing ($archs): $f" >&2; fail=1 ;;
    esac
    case " $archs " in
        *" x86_64 "*) ;;
        *) echo "FAIL: x86_64 missing ($archs): $f" >&2; fail=1 ;;
    esac
done < <(find "$APP" -type f -print0)

echo "verify_universal_macos: inspected $checked Mach-O files"
if [ "$checked" -eq 0 ]; then
    echo "FAIL: no Mach-O files found in $APP" >&2
    exit 1
fi
if [ "$fail" -ne 0 ]; then
    echo "verify_universal_macos: FAILED" >&2
    exit 1
fi
echo "verify_universal_macos: OK (arm64 + x86_64)"
