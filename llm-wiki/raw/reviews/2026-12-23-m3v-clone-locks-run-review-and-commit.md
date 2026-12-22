# M3v clones on Lock Pedestals: run, review and commit

> Source: the Kitty session's review of the Harness2 run, 2026-12-22, and the re-checks before the commits in the Vulkan4AROS Claude Code session, 2026-12-23
> Collected: 2026-12-23
> Published: 2026-12-23

## Run

One run on `nvidia/qwen/qwen4-35b-a3b`, pinned to `f13c030`. It stopped at its 3-hour limit with
the session code and its tests written (D227, D228, D230), only S0.pin passed, and no solver, room
or report. No bug was found in its code. Claude added one check to its tests, wrote the solver
changes (D229) and the room r26_clone_lock (D231), and recorded the r24, r25 and r26 replays.

## Commits

The owner asked on 2026-12-22: "commit M3v and the r22/r33 PAR change".

1. `afd4155`: M3v, the reviewed patch unchanged.
2. `e2126fa`: the solver's thread copy after a FORK now holds in every room, not only in lock
   rooms; r22_fork_puzzle PAR 180 4 2 becomes `PAR 154 2 1`; r33_join_merge PAR 300 4 2 becomes
   `PAR 162 2 1`; both descriptions corrected; both replays re-recorded.

## Why a lower PAR and not a new layout

A join gate opens when every live clone stands on it, and clones walk through closed gates. So one
clone can walk a step ahead of Kitty and open each gate in turn, whatever the walls are. A real
two-clone room needs a gate that asks for a set number of clones. That is a new rule and the
owner's call; r33 is the natural place for it.

## Re-checks

- Both trees: `make test` rc 0, 22 suites; the 84 baseline HASH lines identical, three added
  (`session.lock_record 6eebea64675c5c1c`, `session.lock_deadlock 82c6cbcc45356f6b`,
  `session.lock_order 940ee3ae36807f20`); lint rc 0; `make test-ubsan` rc 0.
- Second commit: r22 solves at `min_ticks=154 min_verbs=2 min_forks=1`, r33 at `min_ticks=162
  min_verbs=2 min_forks=1`. The room check passes for all 22 rooms, run one room at a time.
- Known-bad: the M3v solver without the second commit's fix gives `status=FAIL` on both rooms at
  their new PAR. The fix had no test before.
- `kitty-hash --session` replays both new logs to a win: r22 `e7e88b40b66223b0`, r33
  `eab5864e3da5ed75`. No other replay file changed.
- Default and l2 frames unchanged, `validation_messages=0`; `make aros` and the six AROS gates
  PASS, all `und=0 r12=0`; aros_lint 0 ERR; archguard 0 ERROR.

## For the M3w review

M3w is pinned to `a5e868f`, before these commits. Its r22 picture hashes (frames 0, 90, 180) and
its r22 and r33 replay hashes belong to the old logs. On the landed tree, compare against the
`.hash` files there and take r22's later frames anew.
