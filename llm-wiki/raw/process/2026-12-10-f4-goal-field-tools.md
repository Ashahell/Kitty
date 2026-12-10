# F4 goal-distance field in the host tools: owner decision and result

> Source: owner decision relayed by the coordinating session, and the implementing session's record (commit `0b559fc` on `main`, not pushed), 2026-12-10
> Collected: 2026-12-10
> Published: 2026-12-10

## Owner decision

Decision 4 of the splat/flowfield delta: "Yes, tools first". Implement F4, the goal-distance field in the host tools; decisions 1–3 stay open.

## What was built (commit `0b559fc`)

- `tools/goalfield.{h,cpp}`: one integer BFS from WIN over the walls the sim itself sees (`sim_wall_at`), 4 neighbours, fixed N,E,S,W order, `u16` distances, `GF_UNREACHED = 0xFFFF`. Ticks = distance × `TICKS_PER_CELL`. Gates, entities and cancel-seals are ignored, and seals only add walls, so the bound never overestimates.
- `kitty-cc` refuses a PAR below the bound and a WIN unreachable from SPAWN, with the Guru line at the PAR line:
  `Software Failure. tests/rooms-bad/bad_par_below_bound.room:5: PAR 32 below goal-distance bound 40` and
  `Software Failure. tests/rooms-bad/bad_walled_goal.room:4: WIN 3,3 unreachable from SPAWN 1,1`.
  Its report line gains `bound=` (r12_mixed: `par=160 bound=72`).
- `kitty-solve` (`tools/solve.cpp`): a state is pruned when cost + h exceeds the bound or the best found so far, before the memo.
- `t-level`: every good room's PAR meets the bound; the known-bad PAR room is flagged (bound 40 > PAR 32); the walled goal has no bound; along each solution h never overestimates (checked at whole-cell states), and a planted 2× heuristic fails the same check. `t-level checks=234 fails=0`.
- `tests/rooms/check.sh` gains `CC.negative.bad_par_below_bound.room`: `CENSUS rooms pass=42 fails=0 blocked=0`.

## Hash constraint: unchanged

Before and after, compared:
- `t-level` `HASH level.replay.*` lines (12): identical.
- `kitty-solve --log` over the 14 corpus rooms: every `.krpl` byte-identical to `tests/replays/`; `kitty-hash --verbs` over the corpus: identical.
- `make replays` output: identical; `tests/replays/` unchanged in git.
- min_ticks and min_verbs unchanged in every room.

## Expansions (budget 500000)

| Room | Before | After |
|---|---|---|
| r01_corridor | 285 | 85 |
| r02_detour | 746 | 63 |
| r03_block | 367 | 50 |
| r04_patrol | 8419 | 225 |
| r05_two_patrols | 22088 | 464 |
| r06_forbid | 19216 | 1278 |
| r07_sema | 240 | 45 |
| r08_sema_series | 531 | 63 |
| r09_mutex | 544 | 219 |
| r10_requester | 1131 | 324 |
| r11_forbid_long | 42677 | 2512 |
| r12_mixed | 57530 | 6179 |
| long_walk | 62293 | 8085 |
| all_verbs | 100093 | 34739 |
| Total | 316160 | 54331 (-82.8%) |

## Gates

`make test` (11 binaries rc=0), `make test-ubsan`, `kitty-lint src`, `tests/rooms/check.sh` (42/0) and `make aros-m2` (with `Docs/Development/aros-env.sh` sourced: `aros-gates: type=REL osabi=AROS abi=1 und=0 r12=0`, `AROS-M2 PASS`) all pass. `src/` is unchanged. The new t-level checks are built for AROS but not run on the guest (no boot).

## Noticed, not fixed

`tools/room_parse.cpp` never resets `g_line` between files, so a second parse in one process reports line numbers offset by the first file's length. `kitty-cc` parses once, so its Guru lines are right.
