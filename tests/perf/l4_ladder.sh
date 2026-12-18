#!/usr/bin/env bash
# D182: the L4 cut ladder on the host (art bible §2.3 steps 1-3).
# Benchmarks l4, l4c1, l4c2, l4c3 in that order with the release engine and
# prints one LADDER line per profile from its BENCH line, then "LADDER done n=4".
# The caller selects the Vulkan driver (export VK_DRIVER_FILES); this script
# does not. Run from the repo root. rc 0 only when all four runs are rc 0 and
# each printed a BENCH line.
set -u
cd "$(dirname "$0")/../.." || exit 1
KITTY=build/linux/kitty
[ -x "$KITTY" ] || { echo "LADDER error: $KITTY missing (make linux)"; exit 1; }
PROFILES="l4 l4c1 l4c2 l4c3"
for n in $PROFILES; do
    [ -f "build/look/$n.lookbin" ] || make -s "build/look/$n.lookbin" || exit 1
done
rc=0
count=0
for n in $PROFILES; do
    out=$("$KITTY" --headless --bench --frames 300 --look "build/look/$n.lookbin" 2>&1)
    krc=$?
    line=$(printf '%s\n' "$out" | grep '^BENCH ' | tail -1)
    if [ "$krc" -ne 0 ] || [ -z "$line" ]; then
        echo "LADDER $n error rc=$krc"
        rc=1
        continue
    fi
    field() { printf '%s\n' "$line" | grep -o " $1=[^ ]*" | head -1 | cut -d= -f2; }
    internal=$(field internal); points=$(field points); fog=$(field fog)
    med=$(field ms_med); p95=$(field ms_p95)
    if [ -z "$internal" ] || [ -z "$points" ] || [ -z "$fog" ] || [ -z "$med" ] || [ -z "$p95" ]; then
        echo "LADDER $n error: BENCH line lacks a field: $line"
        rc=1
        continue
    fi
    echo "LADDER $n internal=$internal points=$points fog=$fog ms_med=$med ms_p95=$p95"
    count=$((count + 1))
done
echo "LADDER done n=$count"
[ "$count" -eq 4 ] || rc=1
exit $rc
