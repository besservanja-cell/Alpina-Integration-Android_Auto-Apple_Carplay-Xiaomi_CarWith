#!/usr/bin/env bash
set -euo pipefail

# Official ADB port-forwarding helper for testing Xiaomi CarWith / Baidu CarLife
# channels documented in `wangxso/mcarplay` over a normal USB cable.
#
# NOTE: Forwarding alone is a transport bench step. It does NOT by itself start
# CarWith projection, negotiate capabilities, decode video, or guarantee that
# HyperOS 4 exposes all listeners on every build.

PORTS=(7240 8240 9240 9241 9242 9340 9440)

if ! command -v adb >/dev/null 2>&1; then
    echo "Error: 'adb' is not installed or not in PATH." >&2
    exit 1
fi

MODE="add"
if [[ "${1:-}" == "--remove" ]]; then
    MODE="remove"
elif [[ "${1:-}" == "--help" || "${1:-}" == "-h" ]]; then
    echo "Usage: $0 [--remove]"
    echo "Forwards (or removes) TCP ports: ${PORTS[*]}"
    exit 0
elif [[ $# -gt 0 ]]; then
    echo "Unknown argument: $1 (expected --remove or no args)" >&2
    exit 2
fi

echo "Checking authorized ADB devices..."
adb devices

if [[ "$MODE" == "remove" ]]; then
    for p in "${PORTS[@]}"; do
        adb forward --remove "tcp:${p}" 2>/dev/null || true
    done
    echo "Removed CarLife port forwards."
    adb forward --list
    exit 0
fi

for p in "${PORTS[@]}"; do
    adb forward "tcp:${p}" "tcp:${p}"
done

echo "Configured forwards (transport bench only — not a full CarWith session):"
adb forward --list
