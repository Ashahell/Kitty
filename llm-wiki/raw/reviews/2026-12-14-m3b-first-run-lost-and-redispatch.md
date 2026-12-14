# M3b: first run 12/12 and verified, patch lost before apply, re-dispatched on e6fc797

> Source: Harness2 output of the first run (census, report), the independent worktree re-run, the
> owner's messages and the re-dispatch, Kitty session, 2026-12-10 and 2026-12-14
> Collected: 2026-12-14
> Published: 2026-12-14

# First run (2026-12-10)

Harness2, `model=opencode/big-pickle`, prompt pinned at `1765eb5`. `CENSUS chain ok gates=12
pass=12 fails=0 blocked=0`. `changes.patch`: 7 files, 411 insertions, 77 deletions. Eight plants,
each FAILed its case. Departure: the test-ubsan t-save build also needed `fs.o` (one compile line
and its link). The AROS `fs.cpp` used `NOLIBINLINE`/`NOLIBDEFINES` so `CreateDir`/`DeleteFile` are
named stubs in the object.

Independent re-run in a worktree on `d6d924d`: `make test`, test-ubsan, lint rc 0; `ROOMS PASS`;
`t-save checks=187 fails=0`; no `system(` in `tests/t-save.cpp`; no `"/Saves` in `save.cpp`; the
HASH lines of t-sim, t-snapshot, t-input, t-level, t-flowfield identical to main; all 14 corpus
replays MATCH; `AROS-M3A PASS`, `AROS-M2 PASS`. Code review found no defect.

# Lost before apply

Owner (2026-12-14): "Yes, apply and commit". The patch's only copy was in the session scratch
folder, which had been wiped; no copy existed under `~/Work` or `/tmp`, and the Harness2 workspace
is deleted after each run. Nothing was applied. Meanwhile `main` had gained M3c (`3968aa0`) and
M4a (`18d6904`).

# Re-dispatch (2026-12-14)

Owner: "Yes, re-dispatch". The prompt was re-pinned to `e6fc797` (tree `a639831`) and its facts
re-measured: `make test` rc 0 with 15 suites (`t-session` included), `t-save checks=156 fails=0`,
`t-flowfield checks=93 fails=0`, `t-session checks=36 fails=0`, `CENSUS rooms pass=42 fails=0
blocked=0`, `AROS-M3A PASS`, `AROS-M2 PASS`. The Vulkan4AROS audit at `5089788d`: rc 0, `Audit
complete: 0 error(s), 0 warning(s)`, so S-v4a now expects 0 errors. D115 now names the test-ubsan
t-save link (the first run's departure); S-hash adds `t-session`. Output goes to
`build/m3b-run/` in the repo (git-ignored) instead of the scratch folder. Launched with
`h2dispatch.sh --copy Docs --harvest build/m3b -- model=opencode/big-pickle secs=10800`.
