#!/bin/bash
# tests/aros/lane_run.sh <lane> <outdir>
# tests/aros/lane_run.sh --check-transport <outdir>
# tests/aros/lane_run.sh --dry-boot <outdir>   (LR_STUBS=<dir under build/m2>)
#
# The only host-side door to a guest boot in this round (W1). The M2 lane is
# DISKLESS (fifth 2026-12-10 addendum): one Live CD, no DH0:, no DH1:, booted
# through ~/Work/lanes/l0025/diskless/boot.sh. Steps, in order:
#
#   1. D35: resolve <outdir> with `realpath -m` and refuse (exit 3,
#      "outdir outside build/m2") unless it lies under $KR/build/m2/.
#      Nothing is created before this check passes.
#   2. Read BOOTS GRANTED / LANE from
#      Docs/Development/dispatch/m2_aros_opencode_prompt.md and count the lines
#      already in build/m2/boots.txt; refuse (exit 3, "no boots granted") on a
#      wrong lane, no grant, or an exhausted grant. This refusal comes before
#      the boots.txt write, so a refused call never consumes a boot.
#   3. D41: before the ledger line, count the lane's NON-EMPTY boot records
#      newer than build/m2/baseline.done; if count != boots.txt lines, refuse
#      (exit 3, "ledger mismatch"). The ledger is build/m2/boots.txt. The
#      launcher's records are non-empty (the sixth 2026-12-10 addendum); the
#      round's old 0-byte dry-boot stub records are not counted, and the stub
#      now writes its own records under build/m2/stubs/boots/, never
#      ~/Work/lanes/.
#   4. preflight: D40 (b) port check, (d) lane running check, then start the
#      server, then (c) liveness check. One function, used by both runner modes.
#      Write one boots.txt line, then boot through the lane's own launcher.
#   5. Make every directory of build/aros-pkg/ under RAM:kitty, then deploy
#      it file by file with one --put each (absolute paths), verify with
#      `List RAM:kitty`, make the out/ tree, then send each command line of
#      prelude.aros as its own exec (D58); a line that does not answer rc=0
#      prints "prelude failed at line <n>", fetches what exists, stops the
#      lane and exits 10. Then the D33 probes p -> pt -> ptr, each as
#      `Execute RAM:kitty/run_<name>.aros >RAM:kitty/out/sh_<name>.log`.
#      An exec that gets no answer at all (the client's TIMEOUT) means the
#      agent is wedged: print "guest agent wedged at <what>", send nothing
#      more, stop the lane and exit 6.
#   6. Only when the probe passed (rc_p.txt is rc=0 and run_p.log has a
#      vk_loader= line) run the eleven M0b runs; otherwise print
#      "probe failed; ladder not run", fetch what exists, stop the lane and
#      exit 8.
#
#   6b. D103 (M2): after the probe, one exec of RAM:kitty/run_m2.aros, which
#      CDs to RAM:kitty (t-level opens its rooms by the repo-relative path
#      "tests/rooms/<room>.room" and writes its solver log to
#      "build/tests/t-level.replay.log"; the package mirrors the room layout,
#      and the harness creates build/tests itself under an IF-guarded MakeDir
#      before any binary runs — seventh 2026-12-10 addendum) and runs each
#      harness binary (t-sim, t-snapshot, t-input, t-level, kitty-hash) as its
#      own command line, each writing out/hash_<binary>.txt
#      (the D99 HASH lines) and out/rc_<binary>.txt. The host fetches both per
#      binary; H7 compares the hash sets against the Linux corpus. The last
#      kitty-hash line is the H2-AROS known-bad: the same one-bit flipped log
#      S-replays flips (r06_forbid, one bit 8 bytes from the end), deployed as flip.krpl and
#      checked against r06_forbid's hash — it must MISMATCH on the guest, rc
#      in out/rc_h2_flip.txt. No --name on it: it adds no HASH line, so H7's
#      set is the corpus's alone. Every per-entry rc (rc_h2_<case>.txt, one
#      per corpus entry) is fetched too: boot 5 wrote them on the guest and
#      left them there, because the fetch list did not name them.
#   7. Fetch RAM:kitty/out into <outdir> and write <outdir>/host_wall.txt as
#      "<name> start=<epoch s> end=<epoch s>" per run. On RUNNING (the guest
#      agent answers at its 900 s exec budget) poll `Type` on the run's own
#      rc_<name>.txt (the image has no Exists command); that file is the
#      authority and the host wall ends when it appears (D36). A run with no
#      rc goes in dead.txt, sooner if it faulted on serial; three dead start
#      no more runs (D65).
#   8. D75: the prelude's `Assign >…` listing is held back from step 5 and
#      sent last, after the fetch. A TIMEOUT there prints "guest agent wedged
#      at <what>; the run evidence is already home", sends nothing more and
#      exits 11. Exits 10 and 8 make the same read, then exit with their own
#      code.
#   9. DISKLESS: the M0b steps a diskless guest cannot run are gone from the
#      M2 path — the rebuilt AHI set, the AudioModes and hdaudio.config
#      copies, LANE_AUDIO, the `$PROBE idstring` read (a DH1:C path), and the
#      prelude it sends is a diskless copy under build/m2/ with its DH1: lines
#      dropped (tests/aros/prelude.aros is not on the WRITE list). The copy
#      drops the `AROS:` lines too: the diskless CD's Startup-Sequence assigns
#      SYS:, S:, DEVS: and LIBS: and no AROS: (read from the ISO with xorriso),
#      so `Assign LIBS: ADD AROS:Libs` answers "Can't find AROS:Libs" — the
#      same class of unavailable volume as DH1:, and boot 4 proved it before
#      the runner's own guard was widened.
#
# The per-run guest work lives in run_<name>.aros, the same fragments
# m0b-run.aros executes, so the two paths cannot drift apart.
set -u

KR="$(cd "$(dirname "$0")/../.." && pwd)"
VK="$HOME/Work/projects/Vulkan4Aros"
SPIKE="$VK/scripts/spike_server.py"
B="$KR/build/m2"
PKG="$B/pkg"
SERVER_PID=""
LAUNCHED=0
MODE=boot

held() { ss -ltnH "( sport = :$1 )" 2>/dev/null | grep -q .; }

stop_lane() {
    if [ "$MODE" = dry ]; then
        "$LR_STUBS/stop.sh"
    else
        systemctl --user stop l0025-qemu >/dev/null 2>&1 || true
    fi
}

submit() {
    if [ "$MODE" = dry ]; then
        "$LR_STUBS/submit.sh" "$@"
    else
        python3 -B "$SPIKE" submit --spool "$SPOOL" "$@"
    fi
}

on_exit() {
    if [ -n "$SERVER_PID" ]; then
        kill "$SERVER_PID" 2>/dev/null || true
        wait "$SERVER_PID" 2>/dev/null || true
        echo "lane_run: stopped the spike server it started (pid $SERVER_PID)"
    fi
    if [ "$LAUNCHED" = 1 ] && [ "${LANE_KEEP:-0}" != 1 ]; then
        stop_lane
        echo "lane_run: lane stopped"
    fi
}
trap on_exit EXIT

preflight() {
    if held 9099 || held 9100; then
        echo "port 9099 held by $(ss -ltnpH '( sport = :9099 or sport = :9100 )' | head -2 | tr '\n' ' ')" >&2
        exit 9
    fi
    if pgrep -f '^[^ ]*qemu-system.*aros_l0025' >/dev/null; then
        echo "lane l0025 already running" >&2
        exit 9
    fi
    mkdir -p "$1" "$2"
    ( cd "$1" && exec python3 -B -u "$SPIKE" serve --port 9099 --bulk-port 9100 --spool "$2" ) >"$1/spike.log" 2>&1 &
    SERVER_PID=$!
    echo "$SERVER_PID" > "$1/spike.pid"
    for i in 1 2 3 4 5 6 7 8 9 10; do
        if kill -0 "$SERVER_PID" 2>/dev/null && ss -ltnpH '( sport = :9099 )' | grep -q "pid=$SERVER_PID,"; then
            echo "transport ok pid=$SERVER_PID"
            return 0
        fi
        sleep 1
    done
    echo "spike server did not start: $(tail -5 "$1/spike.log")" >&2
    exit 9
}

under_b() {
    case "$(realpath -m "$1")" in "$B"/*) return 0 ;; *) return 1 ;; esac
}

case "${1:-}" in
    --check-transport) MODE=transport; OUT_ARG="${2:-}" ;;
    --dry-boot) MODE=dry; OUT_ARG="${2:-}" ;;
    *) LANE_ARG="${1:-none}"; OUT_ARG="${2:-}" ;;
esac

# ---- 1. D35: the output directory must live under build/m2 ----
if [ -z "$OUT_ARG" ] || ! under_b "$OUT_ARG"; then
    echo "outdir outside build/m2: ${OUT_ARG:-none}" >&2
    exit 3
fi
OUT="$(realpath -m "$OUT_ARG")"

if [ "$MODE" = transport ]; then
    preflight "$OUT" "$OUT/tspool"
    exit 0
fi

# ---- 2. the mode's values; nothing below tests the mode ----
if [ "$MODE" = dry ]; then
    if [ -z "${LR_STUBS:-}" ] || ! under_b "$LR_STUBS"; then
        echo "LR_STUBS outside build/m2" >&2
        exit 3
    fi
    GRANT=1
    AUTH=l0025
    LANE_ARG=l0025
    BOOTS="$OUT/boots.txt"
    LANES="$OUT/lanes"
    LAUNCH="$LR_STUBS/launch.sh"
    SPOOL="$OUT/spool"
else
    PR="$HOME/Work/Kitty/Docs/Development/dispatch/m2_aros_opencode_prompt.md"
    GRANT=$(sed -n 's/^ *BOOTS GRANTED: *\([0-9][0-9]*\) *$/\1/p' "$PR" 2>/dev/null | head -1)
    AUTH=$(sed -n 's/^ *LANE: *\([a-z0-9]*\) *$/\1/p' "$PR" 2>/dev/null | head -1)
    BOOTS="$KR/build/m2/boots.txt"
    LANES="$HOME/Work/lanes"
    LAUNCH="$HOME/Work/lanes/l0025/diskless/boot.sh"
    SPOOL="$HOME/Work/lanes/l0025/spool"
fi
used=0
[ -f "$BOOTS" ] && used=$(grep -c . "$BOOTS")

refuse() {
    echo "no boots granted: lane=${LANE_ARG} authorized=${AUTH:-none} grant=${GRANT:-0} used=$used" >&2
    exit 3
}

[ "$LANE_ARG" = "${AUTH:-none}" ] || refuse
case "${GRANT:-x}" in ''|*[!0-9]*) refuse ;; esac
[ "$GRANT" -gt 0 ] || refuse
[ "$used" -lt "$GRANT" ] || refuse
[ "$LANE_ARG" = l0025 ] || refuse
# ---- the M2 package (D103): the AROS harness binaries, the replay corpus
# and the harness script, assembled under the round's build dir. The third
# 2026-12-10 addendum: rebuilt from `make aros-m2` at the pinned HEAD for
# EVERY boot — a package left from an earlier build must never be booted — and
# the binaries' sha256 recorded for the report.
rm -rf "$PKG" "$KR/build/aros-m2"; mkdir -p "$PKG" "$OUT"
if [ -r "$KR/Docs/Development/aros-env.sh" ]; then
    . "$KR/Docs/Development/aros-env.sh"
fi
if ! ( cd "$KR" && make aros-m2 ) > "$OUT/aros-m2.log" 2>&1; then
    if [ "$MODE" = dry ]; then
        echo "lane_run: make aros-m2 failed in dry mode; the host binaries stand in"
    else
        echo "lane_run: make aros-m2 failed (see $OUT/aros-m2.log)" >&2
        exit 4
    fi
fi
grep -E '^aros-gates:' "$OUT/aros-m2.log" > "$OUT/pkg.aros-gates.txt" 2>/dev/null || true
for b in kitty-hash t-sim t-snapshot t-input t-level; do
    src="$KR/build/aros-m2/$b"
    # a dry boot runs no guest, so the stubs never execute these: the host
    # build stands in for the walk; a real boot needs the AROS build
    if [ ! -f "$src" ] && [ "$MODE" = dry ]; then
        case "$b" in kitty-hash) src="$KR/build/tools/$b" ;; *) src="$KR/build/tests/$b" ;; esac
    fi
    [ -f "$src" ] || { echo "no AROS harness binary: build/aros-m2/$b (run make aros-m2)" >&2; exit 4; }
    cp -f "$src" "$PKG/$b"
done
cp -f "$KR/tests/aros/run_m2.aros" "$PKG/run_m2.aros"
cp -f "$KR/tests/aros/prelude.aros" "$PKG/prelude.aros"
for f in "$KR"/tests/replays/*.krpl; do cp -f "$f" "$PKG/$(basename "$f")"; done
for f in "$KR"/build/replays/*.bin; do cp -f "$f" "$PKG/$(basename "$f")"; done
# t-level opens its rooms by the repo-relative path "tests/rooms/<room>.room"
# (and tests/rooms-bad/ for its two known-bad cases), and the harness CDs to
# RAM:kitty so it resolves exactly as the repo root does on the host: mirror
# the repo's room layout inside the package
mkdir -p "$PKG/tests/rooms" "$PKG/tests/rooms-bad"
for f in "$KR"/tests/rooms/*.room; do cp -f "$f" "$PKG/tests/rooms/$(basename "$f")"; done
for f in "$KR"/tests/rooms-bad/*.room; do [ -e "$f" ] && cp -f "$f" "$PKG/tests/rooms-bad/$(basename "$f")"; done
# H2-AROS's known-bad, deployed with the package: the same one-bit flip
# S-replays makes on r06_forbid.krpl (one bit 8 bytes from the end), built here on the
# host — the guest has no byte editor — so the guest's own kitty-hash must
# MISMATCH it (D104: a check that cannot fail is not a check)
python3 - "$KR/tests/replays/r06_forbid.krpl" "$PKG/flip.krpl" <<'PY'
import sys
s,d=sys.argv[1],sys.argv[2]
b=bytearray(open(s,'rb').read()); b[len(b)-8] ^= 0x01
open(d,'wb').write(b)
PY
if ! ( cd "$PKG" && sha256sum kitty-hash t-sim t-snapshot t-input t-level run_m2.aros flip.krpl ) > "$OUT/pkg.sha256"; then
    echo "lane_run: sha256 of the package failed" >&2
    exit 4
fi
echo "lane_run: rebuilt the M2 package at $PKG ($(wc -l < "$OUT/pkg.sha256" 2>/dev/null || echo 0) sha256 lines)"
[ -x "$LAUNCH" ] || { echo "no launcher: $LAUNCH" >&2; exit 4; }

# ---- 3. D41: ledger check (non-empty records only; the launcher's are) ----
lane_boots=$(find "$LANES/$LANE_ARG" -maxdepth 1 -name 'boot-*.txt' -size +0c -newer "$B/baseline.done" 2>/dev/null | wc -l)
if [ "$lane_boots" -ne "$used" ]; then
    echo "ledger mismatch: $lane_boots non-empty boot records, $used ledger lines" >&2
    exit 3
fi

mkdir -p "$OUT" "$OUT/w" "$OUT/h"
: > "$OUT/host_wall.txt"

# ---- 4. preflight: start server, then ledger line, then boot ----
preflight "$OUT" "$SPOOL"

echo "$(date -Is) $LANE_ARG M2 diskless guest: deploy, prelude, run_m2 harness" >> "$BOOTS"
echo "lane_run: boots.txt now has $(grep -c . "$BOOTS") of $GRANT granted lines"
LAUNCHED=1
bash "$LAUNCH" "M2 guest harness (build/m2)" || { echo "launcher failed" >&2; exit 5; }
DEAD=0
: > "$OUT/dead.txt"
if [ "$MODE" = dry ]; then
    # the stub's own record lives under build/m2/stubs/boots/ (sixth
    # 2026-12-10 addendum); the lane dir stays untouched by a dry boot
    SERIAL=$(sed -n 's/^serial=//p' "$(ls -t "$LR_STUBS/boots"/boot-*.txt 2>/dev/null | head -1)" 2>/dev/null | head -1)
else
    SERIAL=$(sed -n 's/^serial=//p' "$(ls -t "$LANES/$LANE_ARG"/boot-*.txt | head -1)" | head -1)
fi
echo "lane_run: serial log ${SERIAL:-unknown}"



# ---- wait for the guest agent (ping is agent-side liveness) ----
t0=$(date +%s)
until submit --ping --wait 10 >/dev/null 2>&1; do
    now=$(date +%s)
    if [ $((now - t0)) -gt 600 ]; then echo "guest agent did not answer in 600 s" >&2; exit 6; fi
    sleep 5
done
echo "lane_run: guest agent answered after $(( $(date +%s) - t0 )) s"

# ---- 5b. deploy, one --put per file, absolute on both sides ----
submit --exec "MakeDir RAM:kitty ALL" --wait 120 >/dev/null 2>&1
while IFS= read -r d; do
    submit --exec "MakeDir RAM:kitty/${d#./} ALL" --wait 120 >/dev/null 2>&1
done < <(cd "$PKG" && find . -mindepth 1 -type d | sort)
nput=0
while IFS= read -r f; do
    rel=${f#./}
    if ! submit --put "$PKG/$rel:RAM:kitty/$rel" --wait 300 >/dev/null 2>&1; then
        echo "lane_run: put failed for $rel" >&2
        exit 7
    fi
    nput=$((nput + 1))
done < <(cd "$PKG" && find . -type f | sort)
echo "lane_run: put $nput files to RAM:kitty"

# DISKLESS: no AHI set, no AudioModes copy, no hdaudio.config copy — a
# diskless guest has no DEVS: to place them in and no ENVARC: to read them
# from, and the M2 harness opens no audio at all.

lst=$(submit --exec "List RAM:kitty" --wait 120 2>&1)
echo "$lst" | sed -n '1,14p'
for need in prelude.aros run_m2.aros t-sim t-snapshot t-input t-level kitty-hash r06_forbid.krpl flip.krpl; do
    echo "$lst" | grep -q "$need" || { echo "lane_run: deploy check failed: $need missing" >&2; exit 7; }
done

getf() {
    submit --get "RAM:kitty/out/$1:$OUT/$2" --wait 300 >/dev/null 2>&1 || \
        echo "lane_run: get failed for $1" >&2
}

wedged() {
    if echo "$2" | grep -q 'TIMEOUT: no result'; then
        echo "guest agent wedged at $1; nothing more is sent"
        exit 6
    fi
}

# D75: one late exec; a wedge here costs no run, its evidence is already home
late() {
    q=$(submit --exec "$2" --wait 120 2>&1 < /dev/null)
    echo "$q" > "$OUT/exec_$1.log"
    if echo "$q" | grep -q 'TIMEOUT: no result'; then
        echo "guest agent wedged at $3; the run evidence is already home"
        return 1
    fi
}

endreads() {
    # DISKLESS: the AHI prefs and AudioModes reads are gone (no ENVARC:, no
    # DEVS:); the Assign listing is still sent last (D75)
    [ -n "$LISTING" ] || return 0
    late listing "$LISTING" "the Assign listing" || return 1
    getf "assigns.txt" "assigns.txt"
}

# ---- 5c. the out/ tree, then the D32 prelude, one exec per line (D58) ----
submit --exec "MakeDir RAM:kitty/out" --wait 60 >/dev/null 2>&1
submit --exec "MakeDir RAM:kitty/out/p" --wait 60 >/dev/null 2>&1
submit --exec "MakeDir RAM:kitty/out/w" --wait 60 >/dev/null 2>&1
submit --exec "MakeDir RAM:kitty/out/h" --wait 60 >/dev/null 2>&1
submit --exec "Avail >RAM:kitty/out/avail_before.txt" --wait 120 >/dev/null 2>&1
# the diskless prelude's `Assign DEVS: RAM:kitty/Devs` line targets a
# directory the M0b AHI set used to make: make it, so the line cannot fail
submit --exec "MakeDir RAM:kitty/Devs" --wait 60 >/dev/null 2>&1
# t-level's build/tests log directory is made by run_m2.aros itself (IF-guarded MakeDir)

# DISKLESS prelude: the repo's prelude.aros is not on the WRITE list, so the
# runner writes a copy under build/m2/ with its DH1: lines dropped and sends
# that; every other line is unchanged. The AROS: lines go too (sixth-round
# finding, boot 4): the diskless CD assigns no AROS:, and an Assign naming it
# answers a FAIL, which would abort the prelude before the harness runs.
DPRELUDE="$B/diskless-prelude.aros"
grep -v '^[[:space:]]*Assign .*\(DH1:\|AROS:\)' "$KR/tests/aros/prelude.aros" > "$DPRELUDE"
echo "lane_run: diskless prelude $DPRELUDE ($(grep -c . "$KR/tests/aros/prelude.aros") lines in, $(grep -c . "$DPRELUDE") sent)"
if [ "$(grep -c 'DH1:\|AROS:' "$DPRELUDE")" != 0 ]; then
    echo "lane_run: diskless prelude still names DH1: or AROS:" >&2
    exit 4
fi

LISTING=""
: > "$OUT/exec_prelude.log"
pn=0
while IFS= read -r pl || [ -n "$pl" ]; do
    case "$pl" in ''|\;*) continue ;; esac
    case "$pl" in 'Assign >'*) LISTING=$pl; continue ;; esac
    pn=$((pn + 1))
    pout=$(submit --exec "$pl" --wait 120 2>&1 < /dev/null)
    echo "$pout" >> "$OUT/exec_prelude.log"
    echo "$pout" | sed -n '1,4p'
    wedged "prelude line $pn ($pl)" "$pout"
    if ! echo "$pout" | grep -q -- '-> rc=0 ('; then
        echo "prelude failed at line $pn: $pl"
        getf "avail_before.txt" "avail_before.txt"
        endreads
        exit 10
    fi
done < "$DPRELUDE"
echo "lane_run: prelude sent as $pn execs"
# D71: what a bare device name would be looked up against
submit --exec "CD" --wait 60 > "$OUT/exec_cd.log" 2>&1

# DISKLESS: the M0b probe (p/pt/ptr) and the eleven-run ladder are gone from
# the M2 path — their run_*.aros fragments live in the M0b game package, which
# the M2 package does not deploy, so a diskless guest has nothing to execute.
# The harness step below follows the prelude directly.
# ---- 6b. D103: the M2 harness, one exec, each binary its own command line ----
if [ -f "$PKG/run_m2.aros" ]; then
    m2out=$(submit --exec "Execute RAM:kitty/run_m2.aros >RAM:kitty/out/sh_m2.log" --exec-timeout 2400 --wait 2400 2>&1)
    echo "$m2out" > "$OUT/exec_m2.log"
    echo "$m2out" | sed -n '1,6p'
    wedged "run m2" "$m2out"
    for b in t-sim t-snapshot t-input t-level kitty-hash; do
        getf "hash_$b.txt" "hash_$b.txt"
        getf "rc_$b.txt" "rc_$b.txt"
    done
    # the H2-AROS per-entry rcs: one rc_h2_<case>.txt per corpus entry plus the
    # flipped-bit known-bad's rc_h2_flip.txt (boot 5 ran these on the guest and
    # they stayed there: the fetch list did not name them)
    for h in "$KR"/tests/replays/*.hash; do
        getf "rc_h2_$(basename "$h" .hash).txt" "rc_h2_$(basename "$h" .hash).txt"
    done
    getf "rc_h2_flip.txt" "rc_h2_flip.txt"
    getf "sh_m2.log" "sh_m2.log"
else
    echo "lane_run: run_m2.aros missing from the package" >&2
    exit 7
fi
submit --exec "Avail >RAM:kitty/out/avail_after.txt" --wait 120 >/dev/null 2>&1
# DISKLESS: the M0b `$PROBE idstring vulkan_loader` read names a DH1:C path
# and the M2 harness opens no loader, so it is gone.

# ---- 7. fetch RAM:kitty/out ----
getf "avail_before.txt" "avail_before.txt"
getf "avail_after.txt" "avail_after.txt"
getf "assigns.txt" "assigns.txt"

for b in t-sim t-snapshot t-input t-level kitty-hash; do
    getf "hash_$b.txt" "hash_$b.txt"
    getf "rc_$b.txt" "rc_$b.txt"
done
echo "lane_run: wrote $OUT/host_wall.txt"
cat "$OUT/host_wall.txt"
endreads || exit 11
echo "lane_run: lane stops now (LANE_KEEP=1 keeps it up)"
exit 0
