# Determinism and snapshots

> Sources: Engine design rev 5, 2026-10-30; Engine design rev 4 critique, 2026-10-29; GDD v2, 2026-10-28; M1 host implementation session record, 2026-12-09; M1 review fixes, 2026-12-09; Engine design delta proposal, 2026-12-10; M4a run, 2026-12-14; Owner decisions, 2026-12-24; M4m round, 2026-12-24; M4p rewind key, 2026-12-24
> Raw: [Engine design rev 5](../../raw/engine-design/2026-10-30-engine-design-rev5.md); [Rev 4 critique](../../raw/reviews/2026-10-29-engine-design-rev4-critique.md); [GDD v2](../../raw/game-design/2026-10-28-gdd-v2.md); [M1 host implementation session record](../../raw/process/2026-12-09-m1-host-implementation.md); [M1 review fixes](../../raw/reviews/2026-12-09-m1-review-fixes.md); [Splat/flowfield delta](../../raw/engine-design/2026-12-10-splat-flowfield-delta.md); [M4a round](../../raw/process/2026-12-14-m4a-fork-join-round.md); [Owner decisions of 2026-12-24](../../raw/project/2026-12-24-stretch-hub-join-count-rewind-decisions.md); [M4m round](../../raw/reviews/2026-12-24-m4m-owner-decisions-round.md); [M4p rewind key](../../raw/reviews/2026-12-24-m4p-rewind-key.md)
> Updated: 2026-12-24

## Overview

The sim is integer and Q16.16 only, with no libm. The same input log must produce the same state hash on Linux and AROS (C27). One snapshot system serves six features: rewind, FORK record, replay, shareable file, save and CI hash (v2 §5.4). The whole `World` is one POD arena, so a snapshot is a `memcpy`.

## Fixed-point contract

- `qmul` rounds toward −∞ and saturates on overflow, recording `SIM_OVF`.
- `qdiv` truncates toward zero. "`qdiv` saturates and records `SIM_OVF` when the quotient leaves the `int32_t` range (e.g. `INT32_MIN / -1.0`)." Division by zero records `SIM_DIV0`.
- `sim/`, `snapshot/`, `level/` and `input/` compile with `-fwrapv -ffp-contract=off`; CI adds a UBSan job.
- Trig uses a 1025-entry quarter-period sine table, checked into the tree as data.

## Input log

"`InputLine` is two bytes: byte 0 bits 0–3 are the direction mask and bits 4–7 are reserved; byte 1 bit 0 is fire and bits 1–7 are reserved."

Pie and verb commits are derived from hold-ticks (a 25-tick threshold), not extra bytes. Every `World` mutation that doesn't come from an `InputLine` is a logged `Event` (shell `cd`, room transitions, requester choices), applied at Step 0 of its tick.

> **Status: Outdated** (2026-10-29)
> Revision 4 gave three layouts: fire in byte 0 bit 4 (§3.1 comment, §4.7, R14), fire in byte 1 bit 0 (§5.1 table and struct), and two different reserved-bit ranges. Rev 5 fixed one layout in §5.1.

## Snapshot budget

`World` is 10296 B (§5.5 field list). Keyframes are taken every 25 ticks, and the 9 s rewind needs 19 of them. "The fork-moment `World` is kept in one `fork_base` keyframe outside the ring; only one FORK recording is open at a time, so one slot is enough." "`ForkRec` holds 500 ticks because v2 caps a FORK recording at 10 s".

```
BUDGET keyframe=10296 B; ring=19*10296=195624 B; fork_base=10296 B; fork=1000 B; forks=16*1000=16000 B; total=195624+10296+16000=221920 B
```

Budgets stay provisional until M0 measures entity counts. Q07 defaults to full keyframes, with Braid-style delta compression only after a measured budget miss.

> **Status: Outdated** (2026-10-29)
> Revision 4 had no `fork_base`, and its total was 211624 B. v2 says FORK recordings are "an input slice + start snapshot", but rev 4 stored inputs only, and its 450-tick ring was shorter than a 500-tick recording. The rev-4 critique flagged this as blocking.

## State hash and RNG

- `hash_state` is FNV-1a 64-bit over `serialize(World)`, taken at every keyframe and at the end of a replay.
- The RNG is `xorshift64*` seeded via splitmix64. "The `SEED` hex value is zero-extended to 64 bits and used as the splitmix64 state." No RNG draw occurs in 1.0.

## What M1 shipped (2026-12-09)

- `World` compiles at exactly 10296 B and `ForkRec` at 1000 B (static_asserts), every element
  struct all-u32 so the layout is identical on both platforms; `serialize` is a `memcpy` and
  the hash is FNV-1a over those bytes. The 12 greybox rooms solve with minima of 40–129 ticks
  and 0–2 verb-commits.
- Rewind closes any fork recording opened after the target tick — the M1 answer to the rev-2
  critique's fork/rewind state-ownership gap. A frozen world stops the patrol clocks and
  accumulates the frozen ticks per entity, so a resumed sweep continues instead of snapping.

> **Status: Incomplete** (2026-12-14)
> A rewind replays the dense input log and does not re-derive verb commits, so a rewind across
> a verb commit restores the pre-commit world — it lands on the timeline as if the commit never
> happened. The M4a round proved this from both directions and its S-rewindfork gate asserts it.
> The design's "pie and verb commits are derived from hold-ticks, not extra bytes" implies the
> replay should re-derive them; `restore_to_tick` does not, so the derived gesture must be
> re-committed by whoever drives the timeline forward. It applies to every verb (FORBID, MUTEX,
> SEMA, FORK), not only the fork gesture. See
> [M4 implementation status](../process/m4-implementation.md).
- FORBID is a hold: releasing fire unfreezes (starvation accrues while frozen, STARVE_MAX
  2500 ticks in the greybox tuning). Semaphore permits are spent on enter and never return;
  a claimed mutex stays open; requester Cancel seals its linked grid cell.
- The solver links the same sim objects as the app: every search edge is an achievable input
  sequence (8 ticks of a held direction, a 25-tick verb hold, or a 1-tick wait), and
  `kitty-hash --verbs` replays a solved room's 4 B/tick record log to the solver's hash.
  One flipped bit in the final record fails the synctest (H2 known-bad).

## Review fixes (2026-12-09, `160a89f`)

- The dense log is a ring indexed by tick (the line for tick t lives at `log[t % log_cap]`).
  Before the fix it never shifted once full at 512 ticks, so a rewind after roll-off replayed
  stale lines.
- A rewind truncates the abandoned future: keyframes and log lines past the target are
  dropped, so a second rewind cannot replay the discarded timeline, and a restore that cannot
  replay refuses before overwriting the caller's World.
- A semaphore permit is spent once on entering the cell (it was once per tick on it); a
  forkjoin gate needs at least one arrived live clone and any dead clone keeps it shut; an odd
  patrol period no longer overshoots endpoint B.

## Flowfields as derived state (proposed, 2026-12-10)

The proposed flowfields are integer BFS fields with a fixed N, E, S, W tie order. They live outside `World`, so `World` stays 10296 B and the hash is unchanged. They are rebuilt after every `World` restore, so a cache can never carry a timeline that a rewind discarded. See [Splat maps and flowfields](splat-maps-and-flowfields.md).

## Rewind after a JOIN (2026-12-24, D280)

The input log alone is not enough for a rewind in play, because joins, forks and the player's verbs change the World
between two ticks. `session_rewind` keeps a journal of them (512 events, 40 joins with their threads) and does them
again while it replays from the keyframe, feeding the clones as the live session does. `restore_to_tick` is unchanged
and still serves a World without a Session. Since D287 a room also has a keyframe at tick 0, so a rewind reaches its
start; the player rewinds with Backspace, 50 ticks a press.

## See Also

- [Splat maps and flowfields](splat-maps-and-flowfields.md)
- [Engine architecture](engine-architecture.md)
- [Room format](room-format.md)
- [M1 implementation status](../process/m1-implementation.md)
