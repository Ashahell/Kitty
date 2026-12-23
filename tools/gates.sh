#!/bin/bash
# gates.sh - every Kitty gate in one command: side by side, printing only what failed.
#
#   tools/gates.sh [--ref REV] [--patch FILE] [--extra FILE] [--out DIR] [--only LIST] [--update]
#
# Takes:
#   --ref REV     the commit to check (default HEAD). Uncommitted changes are never included.
#   --patch FILE  apply this on top, e.g. a dispatch's changes.patch. Its code has not been
#                 reviewed, so everything then runs in h2dispatch's sandbox (H2DISPATCH), where
#                 only the scratch tree is writable. The gates are this checkout's and the baselines
#                 the commit's, never the patch's.
#   --extra FILE  one more gate for this round: a bash script run in the built tree, exit 0 = pass.
#                 It runs whatever --only says.
#   --out DIR     keep census.txt and every gate's log here (default: a temp dir, kept on failure)
#   --only LIST   comma-separated gate names, e.g. --only lint,host (the build always runs)
#   --update      write tests/gates/*.txt anew from this run, for an intended change. Look at the
#                 diff before committing it. Refused with --patch.
#
# Gates:
#   lint     kitty-lint over src/
#   host     every suite of `make test` returns 0
#   hashes   no suite and no HASH line of tests/gates/hash_lines.txt is gone or different
#            (added ones are listed, not failed)
#   ubsan    make test-ubsan
#   rooms    tests/rooms/check.sh, one room at a time in parallel
#   replays  the solver writes the committed tests/replays/ again, and every log wins
#   frames   the default and l2 frames equal tests/gates/frames.txt, no validation message
#   aros     every aros-* target builds, und=0 r12=0; aros_lint has 0 ERR
#   stack    aros_stack.py: the deepest call chain fits in the stack the engine asks for
#
# Prints: a FAIL or BLOCKED line with the end of its log per failed gate, then one CENSUS line.
# Returns: 0 all passed; 1 a gate failed or was blocked, or the tree did not build; 2 usage.
set -u

SKILL=$HOME/.agents/skills/aros-architecture
# The engine refuses to start with less (src/platform/aros/plat.cpp); the watchdog task's is its
# NP_StackSize there. Raise a number here only together with that code.
STACK_MAIN=262144
STACK_WATCHDOG=32768
AROS_TARGETS="aros aros-m2 aros-m3a aros-m4a aros-m3d aros-m3e aros-m3f"
ALL="lint host hashes ubsan rooms replays frames aros stack"

# --- inside the scratch tree -------------------------------------------------------------------
suites_and_hashes() {
    sed -n 's/^\(t-[a-z0-9]*\) rc=.*/SUITE \1/p' "$O/host.log"
    for f in build/tests/*.log; do grep -a '^HASH' "$f"; done
}
frames() { # one line per frame: LOOK FRAME SHA256
    local l d
    export VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.json
    for l in default l2; do
        d=$O/frames-$l; mkdir -p "$d"
        # shellcheck disable=SC2046 # the look option is two words or none
        env -u KITTY_FOG -u KITTY_POINTLIGHTS -u KITTY_RESOLUTION build/linux/kitty --headless --frames 300 \
            --dump 0,30,150,299 --out "$d" $([ $l = l2 ] && echo --look build/look/l2.lookbin) > "$d.log" 2>&1 \
            || { echo "$l: engine rc=$?" >&2; tail -5 "$d.log" >&2; return 1; }
        grep -q 'validation_messages=0' "$d.log" || { echo "$l: $(grep validation_messages "$d.log" || echo 'no validation_messages line')" >&2; return 1; }
        (cd "$d" && sha256sum -- *.bgra) | sed "s/^\([0-9a-f]*\) [ *]\(.*\)/$l \2 \1/"
        rm -f "$d"/*.bgra
    done
}
g_lint()   { build/tools/kitty-lint src; }
g_host()   { make -s test; }
g_hashes() {
    local gone
    suites_and_hashes | LC_ALL=C sort > "$O/hash_lines.txt"
    [ "$UPDATE" = 1 ] && return 0
    LC_ALL=C comm -13 "$B/hash_lines.txt" "$O/hash_lines.txt" | sed 's/^/added: /'
    gone=$(LC_ALL=C comm -23 "$B/hash_lines.txt" "$O/hash_lines.txt")
    [ -z "$gone" ] || { echo "gone or different:"; echo "$gone"; return 1; }
}
g_ubsan()  { make -s test-ubsan; }
one_room() { # check.sh sees only this room
    local n d; n=$(basename "$1" .room); d=$O/rooms/$n; mkdir -p "$d/r/rooms" "$d/out"
    cp tests/rooms/check.sh "$1" "$d/r/rooms/"; ln -sfn "$PWD/tests/rooms-bad" "$d/r/rooms-bad"
    KITTY_CC=$PWD/build/tools/kitty-cc KITTY_SOLVE=$PWD/build/tools/kitty-solve KITTY_HASH=$PWD/build/tools/kitty-hash \
        KITTY_ROOM_OUT=$d/out bash "$d/r/rooms/check.sh" > "$d/log" 2>&1 && grep -q 'pass=[1-9].*fails=0 blocked=0' "$d/log" \
        || { echo "$n:"; grep -aE ' (FAIL|BLOCKED)|CENSUS' "$d/log" | head -5; return 1; }
}
g_rooms()  { export -f one_room; export O; printf '%s\n' tests/rooms/*.room | xargs -P 4 -I{} bash -c 'one_room {}'; }
g_replays() {
    # in a copy: other gates read tests/replays/ while this writes it
    local C=$O/replays-tree bad=0 f n
    mkdir -p "$C" && cp -a . "$C/" && cd "$C" || return 1
    make -s replays || return 1
    for f in "$T"/tests/replays/*.krpl; do
        n=$(basename "$f" .krpl)
        cmp -s "$f" "tests/replays/$n.krpl" || { echo "$n.krpl: the solver writes another log"; bad=1; }
        # the STAMP line names the commit; the HASH line is the result
        [ "$(grep '^HASH' "$T/tests/replays/$n.hash")" = "$(grep '^HASH' "tests/replays/$n.hash")" ] || { echo "$n.hash: another hash"; bad=1; }
    done
    for f in tests/rooms/*.room; do
        n=$(basename "$f" .room)
        [ -f "$T/tests/replays/$n.krpl" ] || { echo "$n: no committed replay"; bad=1; }
    done
    cd "$T" && rm -rf "$C"
    return $bad
}
g_frames() {
    frames > "$O/frames.txt" || return 1
    [ "$(wc -l < "$O/frames.txt")" = 8 ] || { echo "expected 8 frames"; cat "$O/frames.txt"; return 1; }
    local now; now="# $(grep -a -m1 '^device=' "$O/frames-default.log")"
    sed -i "1i $now" "$O/frames.txt"
    [ "$UPDATE" = 1 ] && return 0
    diff <(grep -v '^#' "$B/frames.txt") <(grep -v '^#' "$O/frames.txt") && return 0
    echo "baseline made with: $(head -1 "$B/frames.txt")"; echo "this run:           $now"
    return 1
}
g_aros()   {
    grep -q . <<< "${AROS_TARGET_CFLAGS:-}" || { echo "no AROS environment (Docs/Development/aros-env.sh)"; return 3; }
    # shellcheck disable=SC2086
    AROS_TARGET_CFLAGS="$AROS_TARGET_CFLAGS -fcallgraph-info=su" make -j4 $AROS_TARGETS || return 1
    ! grep 'aros-gates:' "$O/aros.log" | grep -v 'und=0 r12=0' || return 1
    grep -q 'aros-gates:' "$O/aros.log" || { echo "no aros-gates line"; return 1; }
    python3 -I "$SKILL/aros_lint.py" --kind exe build/aros/kitty
}
g_stack()  {
    grep -q "stack_bytes < ${STACK_MAIN}ull" src/platform/aros/plat.cpp && grep -q "NP_StackSize, $STACK_WATCHDOG" src/platform/aros/plat.cpp \
        || { echo "plat.cpp no longer has the stack sizes this gate checks against"; return 1; }
    python3 -I "$SKILL/aros_stack.py" build/aros/obj --limit $STACK_MAIN --root wd_entry=$STACK_WATCHDOG \
        --unused solve_room_log --unused solve_room_file
}
g_extra()  { bash "$S/extra.sh"; }

run() { # run NAME: one gate, its log and its line in the census
    local t0=$SECONDS rc r
    case ",$ONLY," in ",,"|*",$1,"*) ;; *) return 0 ;; esac
    ( "g_$1" ) > "$O/$1.log" 2>&1; rc=$?
    case $rc in 0) r=PASS ;; 3) r=BLOCKED ;; *) r=FAIL ;; esac
    echo "GATE $1 $r $((SECONDS-t0))s" > "$O/$1.gate"
}

inner() { # inner SCRATCH UPDATE ONLY
    S=$1 UPDATE=$2 ONLY=$3 T=$1/tree O=$1/out B=$1/baseline
    cd "$T" || exit 2
    if ! make -s -j"$(nproc)" shaders linux tools tests > "$O/build.log" 2>&1; then
        echo "GATE build FAIL" > "$O/census.txt"; exit 2
    fi
    run lint &
    ( run host; run hashes ) &
    run ubsan & run rooms & run replays & run frames &
    ( run aros; run stack ) &
    wait
    [ -f "$S/extra.sh" ] && ONLY= run extra
    for g in $ALL extra; do [ -f "$O/$g.gate" ] && cat "$O/$g.gate"; done > "$O/census.txt"
    exit 0
}
if [ "${1:-}" = --inner ]; then shift; inner "$@"; fi

# --- outside -----------------------------------------------------------------------------------
die() { echo "gates: $*" >&2; exit 2; }
K=$(cd "$(dirname "$0")/.." && pwd)
H2DISPATCH=${H2DISPATCH:-$HOME/Work/Opencode/tools/h2/h2dispatch.sh}
ref=HEAD patch= extra= out= only= update=0
while [ $# -gt 0 ]; do
    case $1 in
        --ref) ref=$2; shift 2 ;;
        --patch) patch=$(realpath -e "$2") || die "no patch $2"; shift 2 ;;
        --extra) extra=$(realpath -e "$2") || die "no script $2"; shift 2 ;;
        --out) out=$(realpath -m "$2"); shift 2 ;;
        --only) only=$2; shift 2 ;;
        --update) update=1; shift ;;
        *) die "unknown option $1 (see the header)" ;;
    esac
done
[ $update = 1 ] && [ -n "$patch" ] && die "--update with --patch: apply and review the patch first"
for g in ${only//,/ }; do case " $ALL extra " in *" $g "*) ;; *) die "no gate $g (have: $ALL extra)";; esac; done
rev=$(git -C "$K" rev-parse --verify "$ref^{commit}") || die "bad --ref"
# Docs/ is not in git: a worktree borrows the main checkout's
main=$(dirname "$(git -C "$K" rev-parse --path-format=absolute --git-common-dir)")
base=$K/tests/gates
[ $update = 1 ] || { [ -f "$base/hash_lines.txt" ] && [ -f "$base/frames.txt" ]; } || die "no baselines in $base (--update makes them)"

S=$(mktemp -d "${TMPDIR:-/tmp}/kitty-gates.XXXXXX") || die "no scratch directory"
mkdir -p "$S/out" "$S/baseline"
cp "$0" "$S/gates.sh"; [ -d "$base" ] && cp "$base"/*.txt "$S/baseline/" 2>/dev/null
# the checked commit's own baselines, where it has them
for f in hash_lines frames; do
    git -C "$K" show "$rev:tests/gates/$f.txt" > "$S/b.tmp" 2>/dev/null && mv "$S/b.tmp" "$S/baseline/$f.txt"
done
[ -n "$extra" ] && cp "$extra" "$S/extra.sh"
git clone -q --no-hardlinks --no-checkout "$K" "$S/tree" && git -C "$S/tree" checkout -q --detach "$rev" || die "clone failed"
if [ -n "$patch" ]; then
    git -C "$S/tree" apply --binary --whitespace=nowarn "$patch" || { rm -rf "$S"; die "the patch does not apply to $rev"; }
fi
# shellcheck source=/dev/null
[ -f "$main/Docs/Development/aros-env.sh" ] && . "$main/Docs/Development/aros-env.sh" > /dev/null

if [ -n "$patch" ]; then
    [ -x "$H2DISPATCH" ] || die "no $H2DISPATCH: an unreviewed patch is not run outside a sandbox"
    echo "gates: $(git -C "$K" rev-parse --short "$rev") + $(basename "$patch"), sandboxed"
    # what a patch could use to make a gate pass; for the reviewer's eyes
    git -C "$S/tree" status --porcelain | cut -c4- | grep -E '^(Makefile|tests/(rooms/check\.sh|rooms-bad/|m2/|gates/|replays/)|tools/(gates\.sh|kitty-(lint|hash|solve)))' \
        | sed 's/^/gates: note: the patch changes /'
    "$H2DISPATCH" --sandbox-exec "$S" "$S/tree" bash "$S/gates.sh" --inner "$S" 0 "$only"
else
    echo "gates: $(git -C "$K" rev-parse --short "$rev")"
    bash "$S/gates.sh" --inner "$S" $update "$only"
fi
O=$S/out
[ -s "$O/census.txt" ] || { [ -f "$O/build.log" ] && tail -20 "$O/build.log"; die "no census: the gates did not finish (logs in $O)"; }

while read -r _ g r _; do
    [ "$r" = PASS ] && { [ "$g" = hashes ] && grep '^added: ' "$O/hashes.log" | sed 's/^/gates: /'; continue; }
    echo "--- $g $r"; tail -20 "$O/$g.log" | cut -c1-300
done < "$O/census.txt"
total=$(grep -c '^GATE' "$O/census.txt"); pass=$(grep -c ' PASS' "$O/census.txt"); blocked=$(grep -c ' BLOCKED' "$O/census.txt")
line="CENSUS gates=$total pass=$pass fails=$((total-pass-blocked)) blocked=$blocked"
echo "$line" >> "$O/census.txt"
if [ $update = 1 ]; then
    # D240: no baseline when a gate of the run did not pass — say which
    # files were left alone and why, and exit 1 (the final block does).
    if [ "$total" != "$pass" ]; then
        echo "gates: no baseline written: tests/gates/hash_lines.txt and tests/gates/frames.txt left alone; a gate did not pass (see the FAIL/BLOCKED lines above)"
    else
        for f in hash_lines frames; do
            [ -s "$O/$f.txt" ] || die "--update: this run made no $f.txt (logs in $O)"
        done
        mkdir -p "$base" && cp "$O/hash_lines.txt" "$O/frames.txt" "$base/" && echo "gates: baselines written to tests/gates/; check the diff"
    fi
fi
if [ -n "$out" ]; then mkdir -p "$out" && cp "$O"/*.log "$O"/*.txt "$out/"; where=$out; else where=$O; fi
if [ "$total" = "$pass" ]; then
    rm -rf "$S"; echo "$line"; exit 0
fi
if [ -n "$out" ]; then rm -rf "$S"; else rm -rf "$S/tree"; fi
echo "$line (logs in $where)"
exit 1
