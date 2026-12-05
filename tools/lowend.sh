#!/usr/bin/env bash
# Run a command as if on a weak laptop (Linux, AMD GPU): 2 cores / 4 threads for the command, the CPU capped at
# 2000 MHz and the GPU held in its lowest power state. The two clock limits cover the whole PC while it runs and
# need sudo. They are undone when the command ends, however it ends; a reboot also clears them.
#
#   tools/lowend.sh out/linux-clang/kf4 --disc <image> ...
#   (run it in a terminal: sudo asks for the password there)
#
# LOWEND_MHZ=2000  CPU cap        LOWEND_CORES=2  cores the command gets
# Undo by hand: sudo systemctl stop kf4-lowend
# Not simulated: shared memory of integrated graphics, other drivers, missing GPU features, an older CPU's design.
set -euo pipefail
SYS=${LOWEND_SYS:-/sys} # (another root: for trying the script on a copy)

# --hold PID MHZ (root): limit, wait for PID to end, put back what was there
hold() {
    local pid=$1 khz=$(($2 * 1000)) f
    declare -gA old
    restore() {
        for f in "${!old[@]}"; do
            echo "${old[$f]}" >"$f" || echo "lowend: could not restore $f" >&2
        done
    }
    trap restore EXIT
    trap 'exit 0' INT TERM HUP
    for f in "$SYS"/devices/system/cpu/cpufreq/policy*/scaling_max_freq; do
        old[$f]=$(<"$f")
        echo "$khz" >"$f"
    done
    for f in "$SYS"/class/drm/card*/device/power_dpm_force_performance_level; do
        [[ -e $f ]] || continue
        old[$f]=$(<"$f")
        echo low >"$f"
    done
    while [[ -d /proc/$pid ]]; do sleep 1; done
}

if [[ ${1:-} == --hold ]]; then
    hold "$2" "$3"
    exit
fi
if [[ $# -eq 0 ]]; then
    echo "usage: tools/lowend.sh COMMAND [ARGS...]   (see the top of the script)" >&2
    exit 1
fi

mhz=${LOWEND_MHZ:-2000}
cores=${LOWEND_CORES:-2}
[[ $mhz =~ ^[0-9]+$ && $mhz -ge 800 ]] || { echo "lowend: LOWEND_MHZ must be 800 or more" >&2; exit 1; }
[[ $cores =~ ^[0-9]+$ && $cores -ge 1 ]] || { echo "lowend: LOWEND_CORES must be 1 or more" >&2; exit 1; }
# the first N cores with both their threads
cpus=
for ((c = 0; c < cores; c++)); do
    cpus+=${cpus:+,}$(<"$SYS/devices/system/cpu/cpu$c/topology/thread_siblings_list")
done

sudo systemd-run --quiet --collect --unit=kf4-lowend bash "$(realpath "$0")" --hold $$ "$mhz"
trap 'sudo -n systemctl stop kf4-lowend 2>/dev/null || true' EXIT # (else the service sees us gone within 1 s)
sleep 1
systemctl is-active --quiet kf4-lowend || {
    echo "lowend: the limits did not apply (journalctl -u kf4-lowend)" >&2
    exit 1
}
echo "lowend: CPUs $cpus, capped at $mhz MHz, GPU lowest power state"
taskset -c "$cpus" "$@"
