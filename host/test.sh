#!/usr/bin/env bash
# All checks with the address and undefined-behaviour sanitizers, JOBS parts at a time (default 8).
# usage: host/test.sh WORK_DIR
set -euo pipefail
cd "$(dirname "$0")/.."
work=$1; mkdir -p "$work/obj"
for f in src/*.cpp host/shots.cpp; do
    # Only what changed: older than its source, any header or this script means build again.
    o="$work/obj/$(basename "$f").o"
    [[ -f $o && -z $(find "$f" src/*.hpp src/*.inc host/test.sh -newer "$o") ]] && continue
    clang++ -std=c++20 -O2 -g -fsanitize=address,undefined -fno-sanitize-recover=all -Wall -Wextra -Wpedantic -c "$f" -o "$work/obj/$(basename "$f").o" &
done
for job in $(jobs -p); do wait "$job"; done
clang++ -pthread -fsanitize=address,undefined "$work"/obj/*.o -o "$work/shots-san"
export work
printf '%s\n' maps:{6,7}:{0..10} maps:{0..5} maps:{8,9} garden ui browser chaos c4 keep douse lava steam rates 1 2 3 4 5 pairs:{0..5}/6 | xargs -P "${JOBS:-8}" -I{} bash -c '
    d="$work/part-$(echo "{}" | tr ":/" "--")"; mkdir -p "$d"
    rm -f "$d"/*.world "$d"/settings.txt # saves of the last run would be picked up
    if "$work/shots-san" "$d" "{}" > "$d/log" 2>&1; then echo "ok   {}: $(grep -v "median\|slowest" "$d/log" | tr "\n" " ")"
    else echo "FAIL {}"; tail -25 "$d/log"; exit 1; fi'
