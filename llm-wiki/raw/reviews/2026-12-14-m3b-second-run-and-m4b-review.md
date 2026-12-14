# M3b second run (12/12, verified) and the review of the M4b Dell run

> Source: the Harness2 output in `build/m3b-run/`, the independent worktree re-run in
> `build/m3b-verify/`, and the review of `build/m4b/` in the Kitty session, 2026-12-14
> Collected: 2026-12-14
> Published: 2026-12-14

# M3b second run

Harness2, `model=opencode/big-pickle`, pinned at `e6fc797`. The run reached its 3-hour limit
(h2run exit 5) after its gates and report were written. Census: `CENSUS chain ok gates=12
pass=12 fails=0 blocked=0`. `changes.patch`: 7 files, 427 insertions, 85 deletions.
`SAVE.CANFAIL plants=13 canfail=13`. The Vulkan4AROS audit (S-v4a): `Audit complete: 0
error(s), 0 warning(s)`.

Independent re-run on a fresh worktree of `main` with the patch applied: `make test`,
`make test-ubsan` and `kitty-lint src` rc 0; `ROOMS PASS`; `t-save checks=182 fails=0` (twice
in a row); `grep -c "system(" tests/t-save.cpp` 0; `grep -c '"/Saves' src/save/save.cpp` 0;
the HASH lines of t-sim (18), t-snapshot (11), t-input (5), t-level (12), t-flowfield (4) and
t-session (8) identical to `main`; `make replays` left `tests/replays/` unchanged;
`AROS-M3A PASS`, `AROS-M2 PASS`. Code review found no defect. Not applied to `main` at the
time of writing.

The run's report recorded one departure: the sandbox's fresh checkout has no `build/`, and
`tests/t-session.cpp` reads `build/m4a/rooms/r43_forkjoin.room`, an untracked M4a round output,
so t-session failed 26 of 43 checks with `FAIL r43 parses` until the file was copied in. The
worktree re-run needed the same copy.

# Review of the M4b Dell run

The guest logs `build/m4b/dell-all.txt`, `dell-t-level.txt` and `dell-t-flowfield.txt` hold 58
HASH lines; sorted, they are identical to the 58 HASH lines of the host's t-sim, t-snapshot,
t-input, t-level, t-flowfield and t-session. The deployed re-run's counts match the host
(`t-level checks=234 fails=0`, `t-flowfield checks=93 fails=0`, `t-session checks=36
fails=0`). The parity claim stands.

The M4b record's statement that "M3b has never run" was out of date: M3b had run twice (both
12/12) by then; the first patch was lost before apply, the second was verified as above. The
guest's t-save failure (`checks=156 fails=108`) is the M3a t-save, which M3b replaces; the M3b
t-save has not yet run on the Dell.
