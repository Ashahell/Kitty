# M1 review fixes: snapshot rewind, gate rules, RoomBin layout

> Source: Claude Code review of OpenCode's M1 host work in `~/Work/Kitty`, commit `160a89f` on `main` (pushed), 2026-12-09
> Collected: 2026-12-09
> Published: 2026-12-09

# What was reviewed

OpenCode's M1 host half (`2b8f2f8`) and the two follow-ups (`2e9e1e5`, `e262d6f`), plus the
Vulkan4AROS ICD fix `739b9ce4` (texel-view-compatible storage dims). Five Kitty defects were
found that the existing gates did not cover. Each fix landed with a test that failed on the
previous code (C23).

# Kitty defects fixed in `160a89f`

1. **snapshot/: the dense log never shifted once full.** At 512 ticks (`SIM_LOG_TICKS`) the
   log kept `log[0..cap-2]` and overwrote only the last slot, while `log_start` advanced, so
   any rewind after roll-off replayed stale lines. The log is now a ring indexed by tick: the
   line for tick t lives at `log[t % log_cap]`.
2. **snapshot/: a rewind did not truncate the abandoned future.** After rewinding and playing
   a different future, a second rewind could pick a keyframe or log line from the discarded
   timeline. `restore_to_tick` now drops keyframes and log lines past the target (stale
   keyframe slots are poisoned and the write cursor steps back over them), and a restore that
   cannot replay refuses before overwriting the caller's World.
3. **sim/: one pass spent every semaphore permit.** The permit was decremented once per tick
   while the player stood on the gate cell, not once on entering it. All 12 rooms use `n=1`,
   so `tests/rooms/check.sh` could not see it. A permit is now spent only when the player's
   cell changed this tick.
4. **sim/: a forkjoin gate with no clones was open, and its dead-clone check was
   unreachable.** Clone death clears `active` before the gate looked at `state == 3`. The gate
   now needs at least one arrived live clone, and any dead clone keeps it shut (retry
   required).
5. **sim/: an odd patrol period overshot endpoint B** on the return leg (`num > sweep`). The
   parser only emits even periods (`period = 2 * dist * speed`), so authored rooms were not
   affected; `num` is now clamped to `sweep`.

Hardening in the same commit: `RoomBin`'s implicit padding after `room_id` is an explicit
`pad_id` field, and the on-disk layout is pinned by static_asserts (`seed` at 24, `grid` at 52,
`sizeof(RoomBin) == 4036`).

New checks: t-sim 70 checks (5 new: semaphore drain, leaving spends nothing, forkjoin with no
clone, dead clone, odd-period patrol); t-snapshot 3 new (roll-off replay, rewind truncates the
log, second rewind follows the new timeline).

Two lint lessons: `kitty-lint` matches comments and substrings, so "each new line" hit L7
(`\bnew\s`) and `constexpr` in `sim/`/`snapshot/` hits L3 (`exp2?`).

# Gates after the fixes

`make test` all rc=0, `make test-ubsan` rc=0, `kitty-lint src` rc=0, `make linux` and
`make linux-debug` rc=0, `tests/rooms/check.sh` `CENSUS rooms pass=41 fails=0 blocked=0`,
`make m1-crosscheck` `CROSSCHECK fails=0 blocked=0`.

# Left open (design questions, not fixed)

- `input/` counts and drops `PEV_AXIS` joystick events.
- `V_SEMA_PASS` spends a permit in addition to the one spent on entering the cell.

# Vulkan4AROS `739b9ce4`

The fix is sound: `icd_view_block_of` is the identity for every non-block-to-uncompressed
pair, and `storage_w/h` now follow the slot dims, which equal the image dims in that case.
The first audit run skipped Phase 4b3n because the host ICD objects were missing; after
`scripts/build_host_icd.sh` (0 errors) the audit reads `4 error(s), 0 warning(s)` with 4b3n
PASS. The 4 errors are the pre-existing environment gaps the commit names (AUXF_DEVICE and
alertextra checks against the AROS tree's revision; no provisioned AROS toolchain in that
repo).
