#!/usr/bin/env bash
# No real adb executable or USB device is used.
set -euo pipefail
unset CDPATH
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd -P)
forward=$root/scripts/carwith_adb_forward.sh
bundle=$root/scripts/package_nbt_bundle.sh
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
cd -- "$tmp"
mkdir 'mock bin'
export PATH="$tmp/mock bin:$PATH" MOCK_ADB_TABLE="$tmp/table"
: > "$MOCK_ADB_TABLE"
cat > 'mock bin/adb' <<'MOCK'
#!/usr/bin/env bash
set -euo pipefail
if [[ $1 == get-serialno ]]; then
    [[ ${FAIL_SELECT:-0} == 0 ]] || exit 1
    printf 'mock-device\r\n'
    exit 0
fi
[[ $1 == -s && $2 == mock-device ]]
shift 2
if [[ $1 == get-state ]]; then printf '%s\n' "${ADB_STATE:-device}"; exit 0; fi
[[ $1 == forward ]]
case $2 in
    --list)
        [[ ${FAIL_LIST:-0} == 0 ]] || exit 1
        cat "$MOCK_ADB_TABLE"
        ;;
    --no-rebind)
        [[ $# == 4 && $3 == "$4" && $3 != "${FAIL_ADD:-}" ]] || exit 1
        if grep -Fq " $3 " "$MOCK_ADB_TABLE"; then exit 1; fi
        printf 'mock-device %s %s\n' "$3" "$4" >> "$MOCK_ADB_TABLE"
        ;;
    --remove)
        [[ $# == 3 && $3 != "${FAIL_REMOVE:-}" ]] || exit 1
        awk -v p="$3" '$2 != p' "$MOCK_ADB_TABLE" > "$MOCK_ADB_TABLE.new"
        mv "$MOCK_ADB_TABLE.new" "$MOCK_ADB_TABLE"
        ;;
    *) exit 1 ;;
esac
MOCK
chmod +x 'mock bin/adb'
expect_status() {
    local expected=$1 actual=0
    shift
    "$@" > stdout 2> stderr || actual=$?
    if (( actual != expected )); then
        printf 'Unexpected exit %d, wanted %d for %s\n' "$actual" "$expected" "$*" >&2
        cat stdout stderr >&2
        exit 1
    fi
    if grep -q 'mock-device' stdout stderr; then
        printf '%s\n' 'Device identifier was logged' >&2
        exit 1
    fi
}

expect_status 0 env FAIL_SELECT=1 "$forward" --help
expect_status 2 "$forward" --remove --extra
expect_status 2 "$forward" --add
expect_status 1 env FAIL_SELECT=1 "$forward"
expect_status 1 env ADB_STATE=unauthorized "$forward"
expect_status 1 env FAIL_LIST=1 "$forward"
[[ ! -s $MOCK_ADB_TABLE ]]
printf 'other tcp:7777 tcp:7777\nmock-device tcp:7240 tcp:7240\n' > "$MOCK_ADB_TABLE"
cp "$MOCK_ADB_TABLE" original
expect_status 1 env FAIL_ADD=tcp:9241 "$forward"
cmp original "$MOCK_ADB_TABLE"
printf 'other tcp:9340 tcp:9340\n' >> "$MOCK_ADB_TABLE"
cp "$MOCK_ADB_TABLE" foreign
expect_status 1 "$forward"
cmp foreign "$MOCK_ADB_TABLE"
expect_status 1 "$forward" --remove
grep -q '^other tcp:9340 tcp:9340$' "$MOCK_ADB_TABLE"
printf 'mock-device tcp:7240 tcp:1234\n' > "$MOCK_ADB_TABLE"
expect_status 1 "$forward" --remove
grep -q 'tcp:7240 tcp:1234' "$MOCK_ADB_TABLE"
cp original "$MOCK_ADB_TABLE"
expect_status 0 "$forward"
expect_status 0 "$forward"
[[ $(wc -l < "$MOCK_ADB_TABLE") == 8 ]]
expect_status 1 env FAIL_REMOVE=tcp:8240 "$forward" --remove
[[ $(wc -l < "$MOCK_ADB_TABLE") == 2 ]]
expect_status 0 "$forward" --remove
expect_status 0 "$forward" --remove
[[ $(cat "$MOCK_ADB_TABLE") == 'other tcp:7777 tcp:7777' ]]

expect_status 2 "$bundle"
expect_status 1 "$bundle" missing 'out dir'
printf '#!/bin/sh\nexit 42\n' > '-fake program'
expect_status 1 "$bundle" '-fake program' 'out dir'
chmod +x -- '-fake program'
expect_status 1 "$bundle" '-fake program' $'truncated\n'
[[ ! -e truncated ]]
expect_status 0 "$bundle" '-fake program' 'out dir'
expect_status 0 "$bundle" '-fake program' 'out dir/'
(cd 'out dir' && sha256sum -c SHA256SUMS)
mkdir 'empty dir'
expect_status 0 "$bundle" '-fake program' 'empty dir'
cmp 'empty dir/SHA256SUMS' 'out dir/SHA256SUMS'
ln -s 'out dir' linked
expect_status 1 "$bundle" '-fake program' linked
printf 'untouched\n' > sentinel
mkdir unsafe
ln -s ../sentinel unsafe/alpina_carwith_nbt
ln -s ../sentinel unsafe/SHA256SUMS
ln -s ../sentinel unsafe/alpina_b3_nbt.example.json
expect_status 1 "$bundle" '-fake program' unsafe
[[ $(cat sentinel) == untouched ]]
printf 'extra\n' > 'out dir/.untracked'
expect_status 1 "$bundle" '-fake program' 'out dir'
[[ -f 'out dir/.untracked' ]]
printf 'changed\n' >> 'empty dir/alpina_carwith_nbt'
expect_status 1 "$bundle" '-fake program' 'empty dir'
if compgen -G '.alpina-bundle.*' >/dev/null; then exit 1; fi
echo 'ADB mock and bundle checks passed'
