#!/usr/bin/env bash
set -euo pipefail

if [[ $# -ne 2 ]]; then
    echo "Usage: $0 <path-to-alpina_carwith_nbt> <output-dir>" >&2
    exit 2
fi

BINARY="$1"
OUTDIR="$2"
REPO_ROOT="$(cd "$(dirname "$0")/.." && pwd)"
CONFIG="$REPO_ROOT/config/alpina_b3_nbt.example.json"

if [[ ! -f "$BINARY" ]]; then
    echo "Binary not found: $BINARY" >&2
    exit 1
fi

if [[ ! -f "$CONFIG" ]]; then
    echo "Example config not found: $CONFIG" >&2
    exit 1
fi

mkdir -p "$OUTDIR"
cp "$BINARY" "$OUTDIR/alpina_carwith_nbt"
cp "$CONFIG" "$OUTDIR/alpina_b3_nbt.example.json"
chmod 755 "$OUTDIR/alpina_carwith_nbt"

(
    cd "$OUTDIR"
    LC_ALL=C sha256sum alpina_carwith_nbt alpina_b3_nbt.example.json > SHA256SUMS
)

echo "Bundle ready in $OUTDIR with SHA256SUMS"
