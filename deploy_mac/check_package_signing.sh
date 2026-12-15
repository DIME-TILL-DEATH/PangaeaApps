#!/bin/bash
# Verify installer signature and the expected AMT installer identity.
set -u
PKG="${1:-}"; MODE="${2:-}"
if [ -z "$PKG" ] || [ ! -f "$PKG" ] || { [ "$MODE" != appstore ] && [ "$MODE" != standalone ]; }; then
    echo "usage: $0 <installer.pkg> <appstore|standalone>" >&2; exit 2
fi
if ! details=$(pkgutil --check-signature "$PKG" 2>&1); then echo "$details" >&2; echo "FAIL: invalid installer signature: $PKG" >&2; exit 1; fi
if [ "$MODE" = appstore ]; then expected="3rd Party Mac Developer Installer: AMT corporation S.R.L. (4PGXCAZDT5)"
else expected="Developer ID Installer: AMT corporation S.R.L. (4PGXCAZDT5)"; fi
if ! printf '%s\n' "$details" | grep -Fq "$expected"; then echo "$details" >&2; echo "FAIL: expected identity not found: $expected" >&2; exit 1; fi
echo "check_package_signing ($MODE): OK ($expected)"
