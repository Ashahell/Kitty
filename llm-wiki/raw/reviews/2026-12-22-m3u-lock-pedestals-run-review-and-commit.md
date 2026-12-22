# M3u MUTEX Lock Pedestals: run, review and commit

> Source: Harness2 run logs, census and the reviewer's own re-checks in the Kitty session, 2026-12-22
> Collected: 2026-12-22
> Published: 2026-12-22

## Run

One run on `nvidia/qwen/qwen4-35b-a3b`, pinned to `6f2c9a9`, from 11:33 to 14:33. It hit the
3-hour limit (h2run exit 5, "timed out, 68 messages"). Its census had four gates: S0.pin PASS,
S-sim PASS (140 checks), S-host PASS (22 suites), S-hash PASS (81 baseline HASH lines identical).
All code was written: 8 files, 557 insertions, 2 deletions (`sim_types.h`, `level.cpp`,
`sim.cpp`, `t-sim.cpp`, `room_parse.cpp`, `solve.cpp`, `r24_lock.room`, `r25_two_locks.room`).

## Reviewer's kit

Written before the run ended, from the prompt only: 37 scenario checks (take/return, door,
waiting freezes the cursor, lowest slot wins, opposite-order deadlock, zombie and dead clones
keep their locks, V_MUTEX_CLAIM refused on a linked gate, nothing runs without WF_LOCKS).
Mutation-tested: each real mutation tried failed at least one check. A gate script re-runs every
M3u gate on the patch in a detached worktree.

## Review findings (fixed before commit)

1. The pedestal rides in the gate's `retry` flag and seal pair (`room_parse.h` was outside the
   write list), so a bare `retry` on a mutex gate compiled as a pedestal at (0,0). The parser now
   refuses it: `retry not on a mutex gate`.
2. The pedestal-cell check saw only objects declared before the gate. An end-of-parse pass now
   catches a gate, requester or pane declared after it.
3. A clone that died while waiting stayed in `lock_waits` and could make `lock_deadlock` report a
   stale cycle. Dead clones now wait for nothing; their held locks stay held.
4. The `tests/rooms-pending/README.md` line was missing; added.

New tests: `tests/rooms-bad/bad_mutex_retry.room` and `bad_pedestal_late.room` as `check.sh`
CC.negative cases (census formula `rooms*3+8`), and three t-sim dead-waiter checks.

## Gates (reviewer re-run on the fixed tree)

- `make test` 22 suites rc=0; `t-sim checks=143 fails=0`, two runs byte-identical.
- 81 baseline HASH lines identical; new `sim.lock_*` lines: 3.
- Replays 44 OK; the 19 existing rooms compile byte-identical (`rooms_bin.sha256`).
- `r24_lock` solves at `ticks=41`, `r25_two_locks` at `ticks=58`; with the pedestals removed
  neither solves (`status=FAIL`).
- `CENSUS rooms pass=71 fails=0 blocked=0`, `ROOMS PASS`.
- ubsan, lint, frames default and L2 unchanged; AROS gates 6 PASS; Vulkan4AROS audit
  `0 error(s), 0 warning(s)`; archguard 0 ERROR (1 DISCUSS, 1 WARN, both about a new header
  name and the change's scope).

Committed `27265b6` on `main`.
