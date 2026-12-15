#!/usr/bin/env bash
# gen_run_m2.sh — write tests/aros/run_m2.aros from the replay corpus: each
# corpus entry becomes one kitty-hash --check command line with its Linux hash
# (H2-AROS on the guest), and the last line is the H2-AROS known-bad — the
# same one-bit flipped log S-replays flips, which must MISMATCH on the guest
# too. Run after `make replays`; never hand-edit the .aros.
set -eu
HERE=$(cd "$(dirname "$0")" && pwd); REPO=$(cd "$HERE/../.." && pwd)
OUT="$REPO/tests/aros/run_m2.aros"
R06WANT=$(sed -n 's/^HASH replay\.[^ ]* //p' "$REPO/tests/replays/r06_forbid.hash")
{
  echo '; run_m2.aros — the M2 harness (D103): each binary is its own command line and'
  echo '; writes its own evidence. The four t-* binaries print their D99 HASH lines to'
  echo '; out/hash_<binary>.txt; kitty-hash replays every corpus entry with --check against'
  echo '; the Linux hash (H2-AROS), one entry per command line, each rc in out/rc_h2_<name>.txt.'
  echo '; The last kitty-hash line is the H2-AROS known-bad: flip.krpl (the host deploys'
  echo '; r06_forbid.krpl with one bit flipped 8 bytes from the end) checked against r06_forbid'"'"'s own'
  echo '; hash — it must MISMATCH, rc in out/rc_h2_flip.txt. No --name on it: it adds no'
  echo '; HASH line, so H7'"'"'s set stays the corpus'"'"'s alone.'
  echo '; Generated from tests/replays/ by tests/m2/gen_run_m2.sh; do not hand-edit.'
  echo 'Stack 1048576'
  echo 'MakeDir RAM:kitty/out ALL'
  # t-level opens its rooms by the repo-relative path "tests/rooms/<room>.room";
  # the package mirrors that layout under RAM:kitty, so the harness CDs there
  # exactly as the host gates run the binaries from the repo root
  echo 'CD RAM:kitty'
  # t-level also writes its solver log to the repo-relative path
  # "build/tests/t-level.replay.log" and re-reads it in the H2 round-trip loop
  # (tests/t-level.cpp:108). If that directory does not exist under the CWD the
  # loop silently `continue`s past every room and the twelve
  # `HASH level.replay.*` lines are never printed (2026-12-10 seventh addendum:
  # the harness creates the directory itself; the IF guard means the MakeDir
  # runs only when it is missing, so an existing directory cannot fail the line)
  echo 'If NOT EXISTS "RAM:kitty/build"'
  echo '    MakeDir "RAM:kitty/build"'
  echo 'EndIf'
  echo 'If NOT EXISTS "RAM:kitty/build/tests"'
  echo '    MakeDir "RAM:kitty/build/tests"'
  echo 'EndIf'
  for b in t-sim t-snapshot t-input t-level; do
      echo "RAM:kitty/$b >RAM:kitty/out/hash_$b.txt"
      echo 'Echo "rc=$RC" >RAM:kitty/out/rc_'$b'.txt'
  done
  first=1
  for h in "$REPO"/tests/replays/*.hash; do
      name=$(basename "$h" .hash)
      want=$(sed -n 's/^HASH replay\.[^ ]* //p' "$h")
      if [ "$first" = 1 ]; then r='>'; else r='>>'; fi
      # M4c: a forkjoin room's log replays through the session (gen_replays.sh)
      mode=--verbs
      src="$REPO/tests/rooms/$name.room"
      if [ -f "$src" ] && grep -Eq '^GATE .* forkjoin' "$src"; then mode=--session; fi
      echo "RAM:kitty/kitty-hash RAM:kitty/$name.bin RAM:kitty/$name.krpl $mode --name $name --check $want $r""RAM:kitty/out/hash_kitty-hash.txt"
      echo 'Echo "rc=$RC" >RAM:kitty/out/rc_h2_'$name'.txt'
      first=0
  done
  echo "RAM:kitty/kitty-hash RAM:kitty/r06_forbid.bin RAM:kitty/flip.krpl --verbs --check $R06WANT >>RAM:kitty/out/hash_kitty-hash.txt"
  echo 'Echo "rc=$RC" >RAM:kitty/out/rc_h2_flip.txt'
  echo '; rc_kitty-hash.txt is the last kitty-hash line above: the flipped-bit known-bad,'
  echo '; so it must be nonzero — the guest refused to accept the flipped log'
  echo 'Echo "rc=$RC" >RAM:kitty/out/rc_kitty-hash.txt'
} > "$OUT"
echo "gen_run_m2: $OUT ($(grep -c . "$OUT") lines)"