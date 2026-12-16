#!/usr/bin/env bash
set -euo pipefail

if [[ $# -ne 1 || ! -f "$1" ]]; then
    echo "Usage: $0 /path/to/signed-application.aab" >&2
    exit 2
fi

AAB_PATH="$(realpath "$1")"
for tool in jarsigner jar grep realpath; do
    if ! command -v "$tool" >/dev/null 2>&1; then
        echo "Required tool not found: $tool (install JDK 21 and standard shell tools)." >&2
        exit 2
    fi
done

VERIFY_LOG="$(mktemp)"
trap 'rm -f "$VERIFY_LOG"' EXIT

if ! LC_ALL=C jarsigner -verify -verbose -certs "$AAB_PATH" >"$VERIFY_LOG" 2>&1; then
    cat "$VERIFY_LOG" >&2
    echo "AAB signature verification failed." >&2
    exit 1
fi

if ! grep -qi "jar verified" "$VERIFY_LOG"; then
    cat "$VERIFY_LOG" >&2
    echo "The AAB is not signed with a verifiable JAR signature." >&2
    exit 1
fi

ENTRIES="$(jar tf "$AAB_PATH")"
for abi in armeabi-v7a arm64-v8a; do
    if ! grep -Eq "^base/lib/${abi}/[^/]+\.so$" <<<"$ENTRIES"; then
        echo "AAB does not contain native libraries for required ABI: ${abi}" >&2
        exit 1
    fi
done

echo "AAB signature verified."
echo "Both required ABI native-library sets are present: armeabi-v7a, arm64-v8a."
echo "Artifact: $AAB_PATH"
