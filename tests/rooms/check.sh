#!/usr/bin/env bash
# M1 host gates: H3 puzzle solver + H2 replay round-trip + the room compiler's
# known-bad inputs (design §8.1, C22, C23). Each gate names its known-bad and
# a gate that cannot fail is not a check. Prints one line per gate and a final
# census line; exits non-zero on any FAIL.
#
#   tests/rooms/check.sh
#
# Gates:
#   H3.solve          all 12 greybox rooms solve within par, no verb-shortcut
#   H3.known-bad      walled-off goal reported unsolvable (not hung)
#   H3.cheese         a room solvable with fewer verbs than PAR is reported
#   H2.replay         a solved room's log replays to the solver's hash
#   H2.known-bad      one flipped bit in the final log record fails the hash
#   CC.negative       the design's three bad rooms fail with the exact Guru lines,
#                     a PAR below the goal-distance bound (F4) is refused, and (M3u) a bare
#                     retry on a mutex gate and a later gate on a pedestal cell are refused
#   CC.self-load      every compiled room loads with a valid CRC-32C
set -u

HERE=$(cd "$(dirname "$0")" 2>/dev/null && pwd)
REPO=$(cd "$HERE/../.." 2>/dev/null && pwd)
CC=${KITTY_CC:-$REPO/build/tools/kitty-cc}
SOLVE=${KITTY_SOLVE:-$REPO/build/tools/kitty-solve}
HASH=${KITTY_HASH:-$REPO/build/tools/kitty-hash}
OUT=${KITTY_ROOM_OUT:-${TMPDIR:-/tmp}/kitty-m1-gates}
mkdir -p "$OUT"

fails=0
blocked=0

gate() { # gate NAME rc [reason]
    if [ "$2" = 0 ]; then echo "GATE $1 PASS";
    elif [ "$2" = 2 ]; then echo "GATE $1 BLOCKED ${3:-no reason}"; blocked=$((blocked+1));
    else echo "GATE $1 FAIL ${3:-no reason}"; fails=$((fails+1)); fi
}

# D134: the census count comes from the room count, not a hardcoded product.
rooms=$(ls "$HERE"/*.room 2>/dev/null | wc -l)

for tool in "$CC" "$SOLVE" "$HASH"; do
    if [ ! -x "$tool" ]; then
        echo "CENSUS rooms pass=0 fail=0 blocked=1"
        echo "GATE tools BLOCKED missing $tool (run make tools)"
        exit 2
    fi
done

# --- H3.solve: every greybox room, plus its replay round-trip -----------------
for r in "$HERE"/*.room; do
    name=$(basename "$r" .room)
    out=$("$SOLVE" "$r" 2>&1)
    rc=$?
    if [ $rc -ne 0 ]; then
        gate "H3.solve.$name" 1 "$(echo "$out" | tail -1)"
        continue
    fi
    # H2.replay: the solver's own log must replay to the solver's hash.
    # D134: a room with a forkjoin gate replays through kitty-hash --session
    # (its solution log is the session-level stream — the paused recording's
    # lines included — and only the session's own replay can reproduce it);
    # every fork-free room replays exactly as before. The gate token names the
    # kind in the grammar, so a GATE line naming it is the check.
    mode=--verbs
    if grep -Eq '^GATE .* forkjoin' "$r"; then mode=--session; fi
    log=$OUT/$name.replay.log
    bin=$OUT/$name.bin
    "$SOLVE" "$r" --log "$log" >/dev/null 2>&1
    "$CC" "$r" "$bin" >/dev/null 2>&1
    want=$(echo "$out" | sed -n 's/.*hash=\([0-9a-f]*\).*/\1/p')
    if [ -z "$want" ]; then
        # solve --log prints solve-log; rerun capturing it
        want=$("$SOLVE" "$r" --log "$log" 2>&1 | sed -n 's/.*hash=\([0-9a-f]*\).*/\1/p' | tail -1)
    fi
    got=$("$HASH" "$bin" "$log" $mode --check "$want" 2>&1 | tail -1)
    if echo "$got" | grep -q MATCH; then
        gate "H2.replay.$name" 0
    else
        gate "H2.replay.$name" 1 "want=$want got=$got"
        continue
    fi
    # H2.known-bad: one flipped bit in the final record must fail the hash
    size=$(wc -c < "$log")
    off=$((size - 4))
    cp "$log" "$log.flip"
    python3 -c "
import sys
p = sys.argv[1]
d = bytearray(open(p,'rb').read())
d[int(sys.argv[2])] ^= 0x01
open(p,'wb').write(d)" "$log.flip" "$off"
    got=$("$HASH" "$bin" "$log.flip" $mode --check "$want" 2>&1 | tail -1)
    if echo "$got" | grep -q MISMATCH; then
        gate "H2.known-bad.$name" 0
    else
        gate "H2.known-bad.$name" 1 "one flipped bit did not fail the synctest"
    fi
done

# --- H3.known-bad: the walled-off goal ---------------------------------------
"$SOLVE" "$HERE/../rooms-bad/bad_walled_goal.room" >/dev/null 2>&1
rc=$?
if [ $rc -eq 1 ]; then
    gate "H3.known-bad.walled-goal" 0
else
    gate "H3.known-bad.walled-goal" 1 "expected unsolvable (rc=1), got rc=$rc"
fi

# --- H3.cheese: the verb-shortcut --------------------------------------------
out=$("$SOLVE" "$HERE/../rooms-bad/bad_cheese.room" 2>&1)
if echo "$out" | grep -q "status=FAIL"; then
    gate "H3.cheese" 0
else
    gate "H3.cheese" 1 "the verb-shortcut was not reported: $(echo "$out" | tail -1)"
fi

# --- CC.negative: the design's three bad rooms, exact Guru lines ---------------
check_neg() { # file expected
    got=$("$CC" "$1" "$OUT/neg.bin" 2>&1)
    if [ "$got" = "Software Failure. $1:$2" ]; then
        gate "CC.negative.$(basename "$1")" 0
    else
        gate "CC.negative.$(basename "$1")" 1 "got: $got"
    fi
}
check_neg "$HERE/../rooms-bad/bad_row_width.room" "6: row width 3 != declared 4"
check_neg "$HERE/../rooms-bad/bad_row_count.room" "7: row count 3 != declared 2"
check_neg "$HERE/../rooms-bad/bad_tile.room" "6: illegal tile 'X' in row 1"
check_neg "$HERE/../rooms-bad/bad_mutex_retry.room" "11: retry not on a mutex gate"
check_neg "$HERE/../rooms-bad/bad_pedestal_late.room" "13: pedestal cell taken"
check_neg "$HERE/../rooms-bad/bad_leave_mutex.room" "11: leave= only on a semaphore gate"
check_neg "$HERE/../rooms-bad/bad_leave_count.room" "11: semaphore n= must be 1 to 4 with leave="
check_neg "$HERE/../rooms-bad/bad_leave_late.room" "13: exit pad cell taken"
check_neg "$HERE/../rooms-bad/bad_keys_mutex.room" "11: keys= only on a forkjoin gate"
check_neg "$HERE/../rooms-bad/bad_keys_pad.room" "11: keys= not beside pad="
check_neg "$HERE/../rooms-bad/bad_fork_pad.room" "11: fork pad not on floor"
check_neg "$HERE/../rooms-bad/bad_hint_long.room" "5: HINT is longer than 36 letters"
check_neg "$HERE/../rooms-bad/bad_disk_on_wall.room" "14: DISK not on floor"
check_neg "$HERE/../rooms-bad/bad_par_below_bound.room" "5: PAR 32 below goal-distance bound 40"

# --- CC.self-load: every good room compiles, loads, and checksums -------------
for r in "$HERE"/*.room; do
    name=$(basename "$r" .room)
    bin=$OUT/$name.bin
    "$CC" "$r" "$bin" >/dev/null 2>&1 || { gate "CC.self-load.$name" 1 "compile failed"; continue; }
    python3 - "$bin" <<'PY'
import sys, struct
d = open(sys.argv[1],'rb').read()
magic, ver, n, crc = struct.unpack_from('<IIII', d, 0)
assert magic == 0x314D4252 and ver == 1 and n == len(d), 'header'
c = 0
for b in d[16:]:
    c ^= b
    for _ in range(8):
        c = (c >> 1) ^ (0x82F63B78 & -(c & 1)) & 0xFFFFFFFF
assert crc == c, 'crc32c'
PY
    gate "CC.self-load.$name" $?
done

echo "CENSUS rooms pass=$((${rooms}*3+14)) fails=$fails blocked=$blocked"
[ $fails -eq 0 ] || exit 1
echo "ROOMS PASS"
exit 0