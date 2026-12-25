# Room format

> Sources: Engine design rev 5, 2026-10-30; opencode prompt rev 5, 2026-10-29; Engine design rev 3 critique, 2026-10-29; Engine design rev 4 critique, 2026-10-29; M1 host implementation session record, 2026-12-09; Engine design delta proposal, 2026-12-10; F4 goal-field implementation record, 2026-12-10; Owner decisions on the splat/flowfield delta, 2026-12-10; M4a run, 2026-12-14; M4c dispatch prompt, 2026-12-15; M4c run, review and commit, 2026-12-15; Owner decisions, 2026-12-24; M4m round, 2026-12-24; M4n hints round, 2026-12-24; Exit pad and rooms first (owner decision), 2026-12-25; M5a semaphore rooms, 2026-12-25; M5c story of the finale, 2026-12-25
> Raw: [Engine design rev 5](../../raw/engine-design/2026-10-30-engine-design-rev5.md); [Rev 5 prompt](../../raw/dispatch/2026-10-29-engine-design-rev5-prompt.md); [Rev 3 critique](../../raw/reviews/2026-10-29-engine-design-rev3-critique.md); [Rev 4 critique](../../raw/reviews/2026-10-29-engine-design-rev4-critique.md); [Rev 5 hand patches](../../raw/reviews/2026-10-30-rev5-hand-patches.md); [M1 host implementation session record](../../raw/process/2026-12-09-m1-host-implementation.md); [Splat/flowfield delta](../../raw/engine-design/2026-12-10-splat-flowfield-delta.md); [F4 goal field in the tools](../../raw/process/2026-12-10-f4-goal-field-tools.md); [Owner decisions 1–3](../../raw/process/2026-12-10-splat-flowfield-owner-decisions-1-3.md); [M4a round](../../raw/process/2026-12-14-m4a-fork-join-round.md); [M4c dispatch prompt](../../raw/dispatch/2026-12-15-m4c-forkjoin-fix-prompt.md); [M4c run, review and commit](../../raw/reviews/2026-12-15-m4c-run-review-and-commit.md); [Owner decisions of 2026-12-24](../../raw/project/2026-12-24-stretch-hub-join-count-rewind-decisions.md); [M4m round](../../raw/reviews/2026-12-24-m4m-owner-decisions-round.md); [M4n hints round](../../raw/reviews/2026-12-24-m4n-hints-round.md); [Exit pad and rooms first](../../raw/project/2026-12-25-chapter-5-semaphore-and-order-decisions.md); [M5a semaphore rooms](../../raw/reviews/2026-12-25-m5a-semaphore-rooms.md); [M5c story of the finale](../../raw/reviews/2026-12-25-m5c-story-of-the-finale.md)
> Updated: 2026-12-25

## Overview

Rooms are written as text and compiled on the host. `kitty-cc` validates a room and compiles it to a binary `RoomBin`; at runtime the engine loads the binary and checks a CRC-32C, and never parses text. `kitty-solve` checks that every room can be solved within its PAR, has no cheese solutions, and uses exactly its intended verb set (C22). Every error prints the Guru shape `Software Failure. <file>:<line>: <message>`.

## Grammar essentials

- The field order is fixed: `ROOM id w h era`, `SEED 0x…`, `PAR ticks verb-commits clones-max`, `GRID` … `ENDGRID`, `SPAWN`, then `ENTITY`/`GATE`/`PANE` lines, then `WIN exit pos=`.
- `HINT text` (D283, 2026-12-24) may stand once between PAR and GRID: at most 36 letters, shown to the player at the bottom of the
  screen. It is not in the RoomBin, so it changes no hash ([record](../../raw/reviews/2026-12-24-m4n-hints-round.md)).
- Tiles are terrain only (`#` and `.`). Entities, gates and panes are lines, never tiles. `;` is the only comment marker.
- `TICKS_PER_CELL = 8`, a player speed of 6.25 cells/s. PAR ticks must be at least the shortest path × 8. Verb-commits × the 25-tick hold must fit in the PAR ticks, and clones-max is ≤ 16.

## Example room rules (rev 5)

- With every `GATE` cell treated as closed, WIN must be unreachable from SPAWN, so the example needs at least one verb.
- The shipped example `ch1_03` uses the wall at x=8 with a single gap held by the requester `req1`, and `PAR 200 1 0`. The shortest path is 22 cells × 8 = 176 ticks. It has 0 clones because FORK arrives in Ch2.
- There are five negative examples (row width, row count, illegal tile, out of bounds, semaphore n), each a complete room followed by its exact expected Guru line.

> **Status: Outdated** (2026-10-29)
> Revision 3 invented `TICKS_PER_CELL = 2` so that its own PAR would pass. Revision 4's example was an empty box that needed no verb, so it failed the doc's own solver gate (H3). Revision 5 first shipped `PAR 200 1 4`, clones in a Ch1 room; that was patched on 2026-10-30.

## What M1 shipped (2026-12-09)

- `tools/room_parse.{h,cpp}` implements the grammar with line-numbered Guru errors; the
  design's three negative examples fail with exactly the doc's expected lines
  (`row width 3 != declared 4`, `row count 3 != declared 2`, `illegal tile 'X' in row 1`).
- `RoomBin` (magic `RMB1`, version 1) carries the grid at the same 128-wide bit layout as
  `World.grid`, flat 16-byte-aligned rows, and a CRC-32C over the bytes after the crc field;
  `lv_load_room` refuses a magic/version/byte-count mismatch or a bad checksum.
- Two grammar extensions, both marked in the parser: the `kind` production gained `block`
  (a static obstacle for the jump room), and `speed=` is ticks per cell, so
  `period = 2 * dist * speed` with a dwell of `period/8` at each sweep extreme. The dwell is
  what makes a timing crossing possible at all: with cell-exact collision and a one-tick
  position lag, a corridor sweeper cannot be outrun or dodged, so the timing rooms use a
  *door band* the sweep guards.
- The 12 greybox rooms live in `tests/rooms/`, the known-bad fixtures in `tests/rooms-bad/`,
  and `tests/rooms/check.sh` runs the whole gate set (41 gates, 0 fails).

## PAR lower bound (2026-12-10, `0b559fc`)

`kitty-cc` now builds the goal-distance field (an integer BFS from WIN) and refuses a room whose PAR is below it, or whose WIN is unreachable, with the Guru line at the PAR line: `Software Failure. tests/rooms-bad/bad_par_below_bound.room:5: PAR 32 below goal-distance bound 40`. The same field is the solver's A* bound. See [Splat maps and flowfields](splat-maps-and-flowfields.md).

## The `forkjoin` gate (2026-12-14, M4a D126)

The grammar gained a fourth gate type: `GATE id forkjoin pos=x,y`, beside `semaphore`, `mutex`
and `requester`. The `GateKind` and the sim's Step-5 evaluation already existed (the sim has
evaluated forkjoin gates since M1); the change is purely the missing grammar token, so it is
additive — the 42 existing rooms compile byte-identically, which the M4a round's S-hash gate
proved. No shipped room uses it yet: the only fork room (`r43_forkjoin`) is unsolvable until a
sim defect is fixed (`move_actor` blocks a clone at a closed gate cell, while the forkjoin
open-check requires a clone standing on that cell), so it is tracked as a test fixture under
`tests/session/` (`c55703b`; byte-identical, sha256 `e4b244a4…`) rather than promoted into
`tests/rooms/` — the room census is unchanged. (M4c, committed `dd43462` on 2026-12-15, fixed the defect and moved the
room into `tests/rooms/` with `PAR 130 2 1`; the census is now 13 rooms; see [M4 implementation
status](../process/m4-implementation.md).) The fixture's path matters: while the room sat
under the ignored `build/`, t-session failed 26 of 43 checks on a fresh checkout. The design's
own grammar listing still shows only the three kinds and needs the token added (owner doc edit).
See [M4 implementation status](../process/m4-implementation.md).

**A set number of clones (2026-12-24, D281):** `GATE id forkjoin pos=x,y n=N`, N from 1 to 4. The gate is open while
at least N live clones stand on it. Without `n=` every live clone must stand on it, as before.

## The exit pad and the Fork Pad (2026-12-25, M5a)

- **D293:** `GATE id semaphore pos=x,y n=N leave=x,y`, N from 1 to 4. Entering the gate takes one of N places, the exit pad
  gives it back. A clone waits at a full gate, Kitty is blocked. Without `leave=` nothing changes.
- **D294:** `GATE id forkjoin pos=x,y pad=x,y`. In a room with a Fork Pad a recording starts only on it.
- **D300 (M5c):** `GATE id forkjoin pos=x,y keys=x,y`: a keyboard node, where holding FIRE is FORBID. A gate has `pad=` or
  `keys=`, not both.

## Extensions (2026-12-10; accepted or deferred, not implemented)

The splat/flowfield delta proposes an optional `MATERIAL` grid block (one material index per cell, render-only, baked into vertex palette indices) and, only if a chapter asks for it, an entity line `ENTITY id nybble seek goal=player|pad:<id> speed=` that reads a shared flowfield. Existing rooms and their hashes would be unchanged. The owner accepted the `MATERIAL` block for L1–L3 (S3) and deferred `seek` ("Not now") on 2026-12-10. See [Splat maps and flowfields](splat-maps-and-flowfields.md).

## See Also

- [Splat maps and flowfields](splat-maps-and-flowfields.md)
- [Determinism and snapshots](determinism-and-snapshots.md)
- [Game design v2](../game-design/gdd-v2.md)
- [M1 implementation status](../process/m1-implementation.md)
