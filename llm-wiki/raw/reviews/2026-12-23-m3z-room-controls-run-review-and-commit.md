# M3z room controls: run, finish and commit

> Source: the Kitty Claude Code session, 2026-12-23; build/m3z-run (gitignored)
> Collected: 2026-12-23
> Published: 2026-12-23

## The run

`nvidia/qwen/qwen4-35b-a3b`, pinned to `6d9b28b`. After 71 minutes and 34 steps it had changed no
source file; each step sent about 200,000 tokens and took 1.5 to 4 minutes, most of it waiting for the
first reply token. The owner chose "Stop and finish here". The code is the session's prototype.

## What landed

D244 to D248 as in the dispatch prompt. Tests in t-session, t-menu and t-roomview. r10_requester's seal
moved to 2,1; the solver no longer offers Retry.

Regenerated: the logs and hashes of r10_requester (`06ccac3066d6b7ba`), r12_mixed (`e593501ff042ac53`) and
all_verbs (`2b2c120e7b4ae2e6`), and `tests/gates/hash_lines.txt`. `tests/aros/run_m2.aros` was stale: it
lacked nine rooms (r21 to r26, r31 to r33), so AROS runs from that script did not replay them. It has
them now.

## Checks

- On a scratch commit of the same tree: `CENSUS gates=10 pass=10 fails=0 blocked=0`, the round's own gate
  included.
- r03, r06, r09, r10, r11 and r12 won with injected keys in the windowed loop (SDL offscreen, lavapipe);
  three more runs of that gate passed. r06 needed its freeze timed to the parked patrol.
- 14 deliberately broken copies, one rule each: the tests failed on all 14.
- aros_lint on `build/aros/kitty`: 0 ERR, 0 WARN.
- Not tested: a physical keyboard; the controls on AROS.

## Open

Some test objects do not list `session.h` as a dependency in the Makefile. After a change to `Session`,
t-fuzz can fail with false `FAIL rewind` lines until a clean build.
