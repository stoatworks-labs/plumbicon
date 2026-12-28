#!/usr/bin/env bash
set -euo pipefail
unset DISPLAY WAYLAND_DISPLAY
test_bin=${1:-build/pbtest}
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
export PLUMBICON_LOG_DIR="$tmp/logs"
for check in lag comet capacity burn passthrough repeats construct glstate alpha fieldmode; do
    "$test_bin" "--$check"
done
for check in lag comet burn; do
    "$test_bin" "--$check" --repeat 3
done
compare() {
    for n in 1 3; do
        "$test_bin" --size 320x180 --frames 45 "$@" --repeat "$n" --out "$tmp/$n.png"
    done
    cmp "$tmp/1.png" "$tmp/3.png"
}
compare --set Type=1
compare --set Type=2 --set "Field Mode=1" --set Noise=0.6
compare --set Type=4 --set Noise=0.4
head -c 32768 /dev/zero | "$test_bin" --pipe --size 64x64 > "$tmp/raw"
test "$(wc -c < "$tmp/raw")" -eq 32768
python3 demo/tools/check_shaders.py
python3 tools/sweep.py --binary "$test_bin" --jobs 2
