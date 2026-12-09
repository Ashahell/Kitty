#!/usr/bin/env bash
# m1-crosscheck.sh — cross-compile M1's four new modules for AROS x86-64 and
# run the ELF gates on a linked binary. This is the host-side half of M2's
# proof: it catches a portability regression in any commit before the lane
# sees it. It writes nothing outside its own output directory.
#
#   tests/aros/m1-crosscheck.sh
#
# Toolchain resolution (in order): $AROS_CXX, then the Opencode build tree's
# crosstools (the only v1 gnu toolchain on this host — see the wiki's AROS
# platform facts). Sysroot: $AROS_SYSROOT, else the resolved compiler's own
# -print-sysroot. The lane's `make aros` is the full gate; this checks the
# M1 modules only, so it does not need the SDK symlink set the Makefile's
# aros-precheck compares.
#
# Gates (each prints one line and returns rc):
#   compile   every module compiles with 0 warnings under the flag set
#   link      a main + the four modules link with the plain driver
#   elf       Type=REL, OS/ABI=AROS, ABI Version=1, 0 UND GLOBAL
#   r12       0 stale-r12 sites in OUR objects (SDK dos-glue is exempt)
set -u

HERE=$(cd "$(dirname "$0")" 2>/dev/null && pwd)
REPO=$(cd "$HERE/../.." 2>/dev/null && pwd)
OUT=${KITTY_CROSS_OUT:-${TMPDIR:-/tmp}/kitty-m1-cross}
mkdir -p "$OUT"

TC_DEFAULT=/home/miller/Work/Opencode/build/sdk/tools/crosstools
CXX=${AROS_CXX:-$TC_DEFAULT/x86_64-aros-g++}
CC=${AROS_CC:-${AROS_CXX:-$TC_DEFAULT/x86_64-aros-gcc}}
if [ ! -x "$CXX" ]; then
    echo "GATE tools BLOCKED no AROS C++ compiler at $CXX (set AROS_CXX)"
    exit 2
fi
BIN=$(dirname "$CXX")
READELF=${AROS_READELF:-$BIN/x86_64-aros-readelf}
OBJDUMP=${AROS_OBJDUMP:-$BIN/x86_64-aros-objdump}
SYSROOT=${AROS_SYSROOT:-$("$CXX" -print-sysroot 2>/dev/null)}
# gnu-family target flags (the v1 clang set differs; ARROS_TARGET_CFLAGS overrides)
TFLAGS=${AROS_TARGET_CFLAGS:--mcmodel=large -mno-red-zone -mno-ms-bitfields -fno-strict-aliasing -ffixed-r12}
WARN="-std=c++20 -fno-exceptions -fno-rtti -ffp-contract=off -Wall -Wextra -Werror \
-fno-pic -fno-pie -fno-stack-protector -fno-strict-aliasing -mno-ms-bitfields"
INC="-I$REPO/src/include -I$REPO/src/platform/rt -I$REPO/src/sim"

echo "crosscheck toolchain=$CXX sysroot=$SYSROOT"

fails=0
blocked=0
gate() {
    if [ "$2" = 0 ]; then echo "GATE $1 PASS";
    elif [ "$2" = 2 ]; then echo "GATE $1 BLOCKED ${3:-no reason}"; blocked=$((blocked+1));
    else echo "GATE $1 FAIL ${3:-no reason}"; fails=$((fails+1)); fi
}

# --- compile: the four M1 modules -------------------------------------------
compile_rc=0
for m in sim/sim snapshot/snapshot input/input level/level; do
    o=$OUT/$(echo "$m" | tr '/' '-').o
    log=$OUT/$(echo "$m" | tr '/' '-').log
    if ! "$CXX" $TFLAGS --sysroot="$SYSROOT" $WARN -O2 -fwrapv $INC \
            -c "$REPO/src/$m.cpp" -o "$o" 2> "$log"; then
        echo "--- $m compile log ---"; cat "$log"
        compile_rc=1
    fi
    if [ -s "$log" ]; then
        echo "--- $m warnings ---"; cat "$log"
        compile_rc=1
    fi
done
gate "compile" $compile_rc "see logs in $OUT"

# --- link + ELF gates --------------------------------------------------------
main_o=$OUT/main.o
cat > "$OUT/main.cpp" <<'EOF'
#include "sim_types.h"
int main() {
    World w;
    for (u32 i = 0; i < sizeof(World); i++) ((u8*)&w)[i] = 0;
    sim_wall_set(w, 3, 1, true);
    w.player.cell_x = 1; w.player.cell_y = 1;
    w.pad[0].kind = K_GOAL; w.pad[0].x = 5; w.pad[0].y = 1;
    InputLine in; in.dir = DIR_E; in.fire = 0;
    for (u32 i = 0; i < 40; i++) tick(w, in);
    HashState h; hash_state(w, &h);
    return w.player.win ? (int)(h.fnv & 1u) : 2;
}
EOF
if [ $compile_rc -ne 0 ]; then
    gate "link" 2 "the compile gate failed"
    gate "elf" 2 "the compile gate failed"
    gate "r12" 2 "the compile gate failed"
    echo "CROSSCHECK fails=$fails blocked=$blocked"
    exit 1
fi

"$CXX" $TFLAGS --sysroot="$SYSROOT" $WARN -O2 -fwrapv $INC \
    -c "$OUT/main.cpp" -o "$main_o" 2> "$OUT/main.log" || { gate "link" 1 "main compile"; }
"$CXX" $TFLAGS --sysroot="$SYSROOT" \
    "$main_o" $OUT/sim-sim.o $OUT/snapshot-snapshot.o $OUT/input-input.o $OUT/level-level.o \
    -o "$OUT/kitty-m1" 2> "$OUT/link.log"
gate "link" $? "$(cat "$OUT/link.log" 2>/dev/null | head -3)"

hdr=$("$READELF" -h "$OUT/kitty-m1" 2>/dev/null)
tt=$(echo "$hdr" | awk '/^  Type:/{print $2}')
oo=$(echo "$hdr" | awk -F: '/OS\/ABI/{gsub(/ /,"",$2);print $2}')
aa=$(echo "$hdr" | awk '/ABI Version/{print $NF}')
uu=$("$READELF" -s -W "$OUT/kitty-m1" 2>/dev/null | awk '$5=="GLOBAL" && $7=="UND" && $8!=""' | wc -l)
if [ "$tt" = REL ] && [ "$oo" = AROS ] && [ "$aa" = 1 ] && [ "$uu" = 0 ]; then
    gate "elf" 0
else
    gate "elf" 1 "type=$tt osabi=$oo abi=$aa und=$uu"
fi

# our objects must be clean; SDK dos-glue (CallHook/DupFH/___showerror) is exempt
ours=0
for o in "$main_o" $OUT/sim-sim.o $OUT/snapshot-snapshot.o $OUT/input-input.o $OUT/level-level.o; do
    n=$("$OBJDUMP" -d "$o" 2>/dev/null | grep -cE 'movq?[[:space:]]+%rax,[[:space:]]*%r12')
    ours=$((ours + n))
done
gate "r12" $ours "our objects carry $ours stale-r12 sites"

echo "CROSSCHECK fails=$fails blocked=$blocked"
[ $fails -eq 0 ] || exit 1
echo "CROSSCHECK PASS"
exit 0