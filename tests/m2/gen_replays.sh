#!/usr/bin/env bash
# gen_replays.sh — regenerate the M2 replay corpus (D100): per room, the solver's
# record log (<room>.krpl) and its Linux hash (<room>.hash, D102 stamp first),
# written only by this script, never by hand. Deterministic: a second run must
# leave every file byte-identical (S-replays.stable).
#
#   tests/m2/gen_replays.sh            # regenerate into tests/replays/
#
# Corpus:
#   the 12 greybox rooms               tests/rooms/*.room
#   long_walk   a > SIM_LOG_TICKS log  tests/replays/long_walk.room
#   all_verbs   every verb the rooms use, one solution
#                                    tests/replays/all_verbs.room
set -eu

HERE=$(cd "$(dirname "$0")" && pwd)
REPO=$(cd "$HERE/../.." && pwd)
ROOMS="$REPO/tests/rooms"
OUT="$REPO/tests/replays"
VK=${VULKAN4AROS:-$HOME/Work/projects/Vulkan4Aros}
SOLVE="$REPO/build/tools/kitty-solve"
CC="$REPO/build/tools/kitty-cc"
HASH="$REPO/build/tools/kitty-hash"
BIN="$REPO/build/replays"
mkdir -p "$OUT" "$BIN"

HEAD=$(git -C "$REPO" rev-parse HEAD)
TREE=$(git -C "$REPO" rev-parse 'HEAD^{tree}')
CXX=$(g++ --version | head -1)
PIN=$(awk '$1=="upstream_sha"{print $2}' "$VK/src/abi-patches/v1/AROS_PIN" 2>/dev/null || true)
STAMP="STAMP head=$HEAD tree=$TREE cxx=\"$CXX\" aros_pin=${PIN:-none}"

gen_one() { # gen_one <room-src> <case>
    local src=$1 name=$2
    "$CC" "$src" "$BIN/$name.bin" > /dev/null
    "$SOLVE" "$src" --log "$OUT/$name.krpl" > /dev/null
    # M4c: a room with a forkjoin gate has a session-level solution log (the
    # paused recording's lines included); only kitty-hash --session replays it.
    local mode=--verbs
    if grep -Eq '^GATE .* forkjoin' "$src"; then mode=--session; fi
    local h
    h=$("$HASH" "$BIN/$name.bin" "$OUT/$name.krpl" $mode --name "$name" \
        | sed -n 's/^HASH replay\.[^ ]* //p')
    # the corpus stamp names the commit that PRODUCED the corpus (third
    # addendum), never the commit that holds it: when the HASH body is
    # unchanged the existing stamp line is kept, so a rerun never restamps
    keep_stamp=""
    if [ -f "$OUT/$name.hash" ]; then
        old_body=$(sed -n 's/^HASH replay\.[^ ]* //p' "$OUT/$name.hash")
        [ "$old_body" = "$h" ] && keep_stamp=$(sed -n '1s/^STAMP /STAMP /p' "$OUT/$name.hash")
    fi
    {
        if [ -n "$keep_stamp" ]; then echo "$keep_stamp"; else echo "$STAMP"; fi
        echo "HASH replay.$name $h"
    } > "$OUT/$name.hash"
    echo "corpus $name ticks=$(wc -c < "$OUT/$name.krpl" | awk '{print $1/4}') hash=$h"
}

for r in "$ROOMS"/*.room; do
    gen_one "$r" "$(basename "$r" .room)"
done
gen_one "$OUT/long_walk.room" long_walk
gen_one "$OUT/all_verbs.room" all_verbs
echo "replays written to $OUT"