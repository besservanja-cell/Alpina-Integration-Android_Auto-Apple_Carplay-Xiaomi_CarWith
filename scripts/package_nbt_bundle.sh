#!/usr/bin/env bash
# Prepare a local package only. The binary may be a cross-build, never execute it.
set -euo pipefail
export LC_ALL=C
unset CDPATH
umask 077

die() {
    printf 'Error: %s\n' "$1" >&2
    exit 1
}

if [[ $# -ne 2 || -z $1 || -z $2 ]]; then
    printf 'Usage: %s <path-to-alpina_carwith_nbt> <output-dir>\n' "$0" >&2
    exit 2
fi
binary=$1
output=$2
# Command substitution strips trailing newlines. Never publish under a
# different pathname just because dirname or basename normalized the input.
[[ $output != *$'\n'* && $output != *$'\r'* ]] || die 'Invalid output directory.'
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd -P)
config=$root/config/alpina_b3_nbt.example.json
[[ -f $binary && -s $binary && -x $binary && ! -L $binary ]] || die 'Expected a nonempty executable regular file.'
[[ -f $config && -s $config && ! -L $config ]] || die 'Missing or unsafe example configuration.'
command -v sha256sum >/dev/null 2>&1 || die 'sha256sum is required.'
while [[ $output == */ && $output != / ]]; do output=${output%/}; done
leaf=$(basename -- "$output")
[[ $leaf != . && $leaf != .. && $leaf != / && -n $leaf ]] || die 'Invalid output directory.'
parent=$(dirname -- "$output")
mkdir -p -- "$parent"
parent=$(cd -- "$parent" && pwd -P)
output=$parent/$leaf
[[ ! -L $output && ( ! -e $output || -d $output ) ]] || die 'Unsafe output path.'
stage=$(mktemp -d -- "$parent/.alpina-bundle.XXXXXXXX")
cleanup() {
    if [[ -n $stage ]]; then rm -rf -- "$stage"; fi
}
trap cleanup EXIT
trap 'exit 130' INT
trap 'exit 129' HUP
trap 'exit 143' TERM

install -m 755 -- "$binary" "$stage/alpina_carwith_nbt"
install -m 644 -- "$config" "$stage/alpina_b3_nbt.example.json"
(
    cd -- "$stage"
    sha256sum alpina_carwith_nbt alpina_b3_nbt.example.json > SHA256SUMS
    chmod 644 SHA256SUMS
    sha256sum -c SHA256SUMS >/dev/null
)

# Never merge with a stale bundle, replace unknown files or follow output
# symlinks. Identical re-runs are safe. GNU mv -T keeps publication atomic.
if [[ -d $output ]]; then
    shopt -s nullglob dotglob
    files=("$output"/*)
    if (( ${#files[@]} )); then
        (( ${#files[@]} == 3 )) || die 'Use an empty or new output directory.'
        for name in alpina_carwith_nbt alpina_b3_nbt.example.json SHA256SUMS; do
            if [[ ! -f $output/$name || -L $output/$name ]] || ! cmp -s -- "$stage/$name" "$output/$name"; then
                die 'Bundle differs. Use a new output directory.'
            fi
        done
        [[ -x $output/alpina_carwith_nbt ]] || die 'Existing bundle is not executable.'
        printf 'Identical bundle verified in %s\n' "$output"
        exit 0
    fi
fi
chmod 755 "$stage"
mv -T -- "$stage" "$output"
stage=''
printf 'Verified bundle ready in %s\n' "$output"
