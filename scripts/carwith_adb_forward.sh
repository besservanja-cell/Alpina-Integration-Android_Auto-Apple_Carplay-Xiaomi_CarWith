#!/usr/bin/env bash
# Authorized USB/ADB bench only. No activity launch, pairing or phone changes.
set -euo pipefail
export LC_ALL=C
ports=(7240 8240 9240 9241 9242 9340 9440)
mode=add

usage() {
    printf 'Usage: %s [--remove]\n' "$0"
    printf 'TCP ports: %s\n' "${ports[*]}"
    printf '%s\n' 'Use ANDROID_SERIAL to select one authorized device if needed.'
}

die() {
    printf 'Error: %s\n' "$1" >&2
    exit 1
}

if (( $# > 1 )); then usage >&2; exit 2; fi
case "${1-}" in
    --help|-h) usage; exit 0 ;;
    --remove) mode=remove ;;
    '') if (( $# )); then usage >&2; exit 2; fi ;;
    *) usage >&2; exit 2 ;;
esac
command -v adb >/dev/null 2>&1 || die 'adb is not in PATH.'
# Resolve once, then pin every operation. Never print serials or the full
# forward list, which may also contain unrelated devices and endpoints.
serial=$(adb get-serialno 2>/dev/null) || die 'Select one authorized device (ANDROID_SERIAL).'
serial=${serial%$'\r'}
[[ -n $serial && $serial != unknown && $serial != *[[:space:]]* ]] || die 'No unique ADB device.'
device=(adb -s "$serial")
state=$("${device[@]}" get-state 2>/dev/null) || die 'Device unavailable or unauthorized.'
[[ ${state%$'\r'} == device ]] || die 'ADB device must be online and authorized.'

# ADB binds local ports globally. A mapping is ours only on an exact match of
# device, source and destination. Never overwrite or remove a conflicting route.
lookup() {
    local port=$1 list owner source dest extra
    mapping=absent
    list=$("${device[@]}" forward --list 2>/dev/null) || return 1
    while read -r owner source dest extra; do
        [[ $source == "tcp:$port" ]] || continue
        if [[ $mapping != absent || $owner != "$serial" || ${dest%$'\r'} != "tcp:$port" || -n $extra ]]; then
            mapping=conflict
            break
        fi
        mapping=match
    done <<< "$list"
}

remove_match() {
    local port=$1
    lookup "$port" || return 1
    [[ $mapping != absent ]] || return 0
    [[ $mapping == match ]] || return 1
    "${device[@]}" forward --remove "tcp:$port" >/dev/null 2>&1 || return 1
    lookup "$port" && [[ $mapping == absent ]]
}

if [[ $mode == remove ]]; then
    failed=0
    for port in "${ports[@]}"; do
        if ! remove_match "$port"; then
            printf 'Cannot safely remove tcp:%s.\n' "$port" >&2
            failed=1
        fi
    done
    (( failed == 0 )) || exit 1
    printf '%s\n' 'Matching CarLife forwards removed.'
    exit 0
fi

created=()
cleanup() {
    local status=$? port
    trap - EXIT INT HUP TERM
    if (( status != 0 )); then
        for port in "${created[@]}"; do
            remove_match "$port" || printf 'Check tcp:%s manually after failed cleanup.\n' "$port" >&2
        done
    fi
    exit "$status"
}
trap cleanup EXIT
trap 'exit 130' INT
trap 'exit 129' HUP
trap 'exit 143' TERM

for port in "${ports[@]}"; do
    lookup "$port" || die 'Cannot read ADB forward list.'
    case $mapping in
        match) continue ;;
        conflict) die "Local tcp:$port already has a different forward." ;;
    esac
    "${device[@]}" forward --no-rebind "tcp:$port" "tcp:$port" >/dev/null 2>&1 ||
        die "Failed to add tcp:$port without rebinding."
    created+=("$port")
    lookup "$port" && [[ $mapping == match ]] || die "Failed to verify tcp:$port."
done
printf 'CarLife TCP forwards verified: %s (transport only).\n' "${ports[*]}"
