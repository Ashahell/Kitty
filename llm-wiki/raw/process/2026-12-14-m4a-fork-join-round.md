# M4a run: the session's FORK/JOIN is built, and its gates catch a sim defect the forkjoin gate needs fixed

> Source: the M4a round in the Kitty session (2026-12-14): `src/session/session.{h,cpp}` (new),
> `tests/t-session.cpp` (new), `tools/room_parse.cpp`'s forkjoin token, the Makefile's
> `t-session`/`aros-m4a` targets, the gate run under `build/m4a/` (census, logs, plants), and the
> full round report at `build/m4a/report.md`.
> Collected: 2026-12-14
> Published: 2026-12-14

The round from `Docs/Development/dispatch/m4a_fork_join_opencode_prompt.md` (the session wiring
the owner's 2026-12-13 Fork/Join settlement defined), run at pin `bcb889d` on 2026-12-14.

Census: `CENSUS chain ok gates=13 pass=11 fails=2 blocked=0`.

## What the session is

M1 shipped the machine; M4a ships the player path. `Session` (in `src/session/`) owns the
`SnapStore` arena and the recording bookkeeping, and drives the player's gestures from the input
stream — nothing in `src/sim/`, `src/snapshot/` or `src/include/` changed, and S-hash proves the
HASH lines and the corpus are byte-identical to the pin (`sizeof(World)` still 10296).

The semantics implemented (the GDD v2 verb table's FORK row): while a recording is open the World
does not advance — the session is the loop driver, so the pause is "do not call tick()" — and on
the commit the record becomes a clone through the existing `sim_clone_spawn`/`sim_clone_feed`
Step-3 path, at the fork-moment player position, while Kitty continues from the fork moment. No
rollback of the player's own post-fork inputs.

Gestures, all derived from the InputLine stream and the World (so a replay reproduces them):
- **fork** — fire held 25 ticks while the room has a forkjoin gate and no recording is open →
  `verb_commit(V_FORK_COMMIT)` at the tick boundary → the recording opens.
- **commit** — a fire press edge while recording → `verb_commit(V_JOIN_WAIT)` → the clone spawns;
  the 500-tick `ForkRec` cap commits by itself.
- **rewind** — the existing rewind path; a rewind during a recording discards it (M1's rule lives
  in `truncate_after` → `snap_discard_recordings_after`).

The rewind case also settled a determinism fact the round proved and the S-rewindfork gate
asserts: `restore_to_tick` replays the dense input log and does not re-derive verb commits, so a
rewind across a verb commit restores the pre-commit world — the rewind lands on the timeline as
if the commit never happened. It applies to every verb (FORBID, MUTEX, SEMA, FORK), not only the
fork gesture.

The feed order is the round's subtle catch: a clone's `fork_read` line must be fed **before** the
tick that consumes it, because `clone_step` takes `pad1` and advances the cursor whatever the
line holds — a feed after the tick would burn the record's first line on a zero.

## The gates

13 gates, 11 PASS: the host suites (14, `t-session` included), ubsan, lint, the 42 rooms, the
hash baselines, `S-forkhash` (the joined timeline equals a hand-fed clone tick by tick), `S-rewindfork`,
`S-join`, `S-canfail` (5 plants, 5 proved), `S-aros` (`aros-m2`/`aros-m3a`/`aros-m4a` all link at
`und=0 r12=0`, compile and link only — no guest boots), `S-v4a` (rc 0, `0 error(s), 0 warning(s)`).

Two FAILs:
1. **S0.pin** — the previous task's wiki ingest was still uncommitted, so the tree is not the
   pin. State, not the round's work.
2. **S-solver** — the round's finding (below).

## The defect the gates caught (existing `src/sim/`, not fixed)

The forkjoin gate can never open:

- `move_actor` (`src/sim/sim.cpp` ~119–121), the shared player/clone mover, refuses to enter a
  closed gate cell — there is no clone exemption;
- `gate_open`'s `G_FORKJOIN` case (~86–98) opens only when a live clone stands exactly on the
  gate cell.

So the clone can never step onto the cell the open-check requires. `r43_forkjoin` (the round's
fork room, kept under `build/m4a/rooms/`) is therefore unsolvable: `kitty-solve` reports
`min_ticks=0 … status=FAIL`, and `t-session`'s `forkjoin_defect` case shows the clone blocked west
of the gate cell and the win never happening. Per the prompt's stop rule the test was kept and the
line reported, not fixed — `src/sim/` is outside the round's WRITE list. The one-line decision
for the owner: exempt a clone from the gate-cell block for `G_FORKJOIN` (the barrier is where
threads meet — the GDD's JOIN row), after which `r43` solves with one fork.

## Deferred and open

- **D127, the solver's FORK/JOIN edges**, is not implemented: with the room unsolvable the edges
  cannot be verified, and the round writes no unverifiable code. They flip to implementable with
  the sim fix.
- **`r43` is not promoted to `tests/rooms/`**: unsolvable today, `check.sh`'s census arithmetic is
  hardcoded to 12 rooms, and the room's PAR is unverified.
- **The replay-currency gap**: the GDD's "the world pauses" cannot be expressed in the 4 B/tick
  record log `kitty-hash` replays (it ticks every line), and the join's spawn/feed is not in
  `lv_replay` — so a forked timeline cannot round-trip through the tool. The gates were written
  session-vs-session instead. When the design gap is settled, the fork-aware replay belongs
  beside `lv_replay`.
- **M4b**: the AROS parity re-run of the same gates (needs the owner's boot grant).

The round report is `build/m4a/report.md`; the M4b plan is its section 8.