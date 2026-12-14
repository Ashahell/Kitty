# M4a dispatch prompt: the session's FORK/JOIN — the player-facing fork wiring (host only)

> Source: `Docs/Development/dispatch/m4a_fork_join_opencode_prompt.md`, written 2026-12-14 after
> the owner's Fork/Join settlement; the Kitty session's measurements of the same day.
> Collected: 2026-12-14
> Published: 2026-12-14

Owner request: "continue with the next most logical work. use all relevant skills. use the
llm-wiki. use the vulkan4aros llm-wiki. use the vulkan4aros audit script when apporpriate. consult
the internet if needed. be as khronos/vulkan/mesa compliant as possible".

The round the settlement defined: the owner decided on 2026-12-13 that the AGENTS.md
Fork/Join-at-M2 line was stale, that the deterministic core (clone replay in `sim/`, the
inputs-only `ForkRec`, the fork base and recording in `snapshot/`) already shipped at M1 and was
verified across platforms at M2, and that "session wiring is M4's first slice with its own
determinism gates". M4a is that slice: the player's FORK/JOIN wired through the M1 snapshot API,
ahead of the Fork/Join chapters and the *Marchers*.

Authorization: PHASE M4a (host only), `BOOTS GRANTED: 0`, HEAD `bcb889d` (tree `a22e40bd…`).
WRITE: `src/session/session.{h,cpp}` (new), `tools/room_parse.cpp` (the forkjoin gate token,
additive), `tools/solve.cpp` (the FORK/JOIN edges), `tests/rooms/r43_forkjoin.room` (new),
`tests/t-session.cpp` (new), the Makefile (the new objects, `t-session` in TESTS and the test
runner, an `aros-m4a` target on the `aros-m3a` pattern); scratch under `build/m4a/`.

What it fixes: nothing owns a `SnapStore` today (the tests own one; the app has no session),
`V_FORK_COMMIT`/`V_JOIN_WAIT` are stubs in `verb_commit` that no player path calls, the room
grammar accepts only `semaphore` and `mutex` gates, the solver has no fork or join edge, and no
room has a clone. The normative semantics are the GDD v2 verb table's FORK and JOIN rows:

- "**FORK** — fork(): a second thread from the current state | Step on a **Fork Pad**: the world
  pauses, and Kitty records a thread of up to 10 s. On commit, a clone replays that thread *on its
  own Core* from the fork moment, while Kitty continues from the same moment | Ch2"
- "**JOIN** — join / barrier: wait for threads to finish | **Join Gates** open only when every live
  thread has arrived. Arriving threads merge back, and their carried items transfer to Kitty | Ch3"

Deltas:
- D121: the session owns the arena — one `SnapStore` (the §5.3 BUDGET stays) and one `SnapRing`,
  fixed arenas, no heap, no globals, no platform calls, no floats, no libm, no time, no RNG;
  `sizeof(World)` does not move and `src/sim/`, `src/snapshot/`, `src/include/` are not edited.
- D122: FORK pauses the world and opens the recording. The gesture reaches
  `verb_commit(V_FORK_COMMIT)` like every other verb; while the recording is open the session does
  not advance the World (the pause is the session's loop, not a sim change) and every `InputLine`
  is appended with `snap_fork_put`; `snap_fork_begin` already stashes the fork-moment World into
  `fork_base`. The recording ends at the 500-tick cap, a room change, or a rewind. The round
  answers, with citations, the commit gesture, abort, and rewind-during-recording.
- D123: JOIN spawns the recorded thread — `sim_clone_spawn` (slot, fork-moment start tick, recorded
  length, fork-moment player position) fed by `fork_read` + `sim_clone_feed` each tick, the same
  Step-3 path every clone uses; Kitty continues from the fork moment with her own inputs; no
  rollback of the player's post-fork timeline.
- D124: one recording open at a time, sixteen slots reserved (§5.3); a second open recording, a
  join with no open recording, and a join while one is open are FAIL-state cases, not traps.
- D125: the session is platform-neutral; the same code links for AROS and runs unchanged in M4b.
- D126: `GATE <id> forkjoin pos=x,y` in the room grammar, additive (the `GateKind` and the sim's
  evaluation already exist; `r01`–`r42` stay byte-identical); one new room
  `tests/rooms/r43_forkjoin.room`, unsolvable without a fork — the solver proves that, the room
  file does not assert it.
- D127: the solver gains a fork-commit edge and a join edge; it must solve `r43_forkjoin` with
  exactly one fork and set the room's PAR.
- D128: the gesture layer lives in the session (hold-fire-on-node → `V_FORK_COMMIT`; the pie's
  rewind → the existing rewind path), derived from the `InputLine` stream and the World.
  Out of scope, named for the next slice: the pie's thread-cycle and the JOIN merge-back
  ("arriving threads merge back, and their carried items transfer to Kitty", Ch3).
- D129: the known-bad plants — a flipped bit in the record, a join that skips the fork base, a
  rewind that does not truncate, a second open recording, an overrun past 500 ticks.

Gates (13): S0.pin, S-host, S-ubsan, S-lint, S-rooms (`pass=43`), S-hash, S-forkhash (hash equality
across fork), S-rewindfork, S-join, S-solver (one fork room), S-canfail, S-aros
(`aros-m2`/`aros-m3a`/`aros-m4a`, compile and link only — no guest boots), S-v4a.

S-v4a baseline, measured before dispatch: `bash scripts/aros_audit.sh` in Vulkan4AROS at
`e3e02306` (with the owner's uncommitted `scripts/build_v4a_icd_deploy.sh`,
`src/vulkan/hidd_v4a/mmakefile`, `src/vulkan/test_upstream/mmakefile`) exits rc 0 with
`0 error(s), 0 warning(s)`. The four environment errors the M3b and M3c gates baselined
(AUXF_DEVICE, the two alertextra lines, no provisioned toolchain) are closed; the bar is now zero.
The gate fails on any ERROR or warning that was not in that baseline.

The *Marchers* check the owner asked for ("the M4 dispatch should check it rather than assume
it"), done in code on 2026-12-14 before this prompt was written:
- No Marchers code exists: the name appears only in the docs (GDD v2/v3, the splat/flowfield
  delta F2, and this prompt).
- The clone/task simulation the disk reuses is `CloneRec clone[MAX_CLONES]` — inside `World`, part
  of the state hash — driven by `sim_clone_spawn`/`sim_clone_feed`. M4a's join adds a *caller* of
  those two functions and no new machinery, so the shared surface is exactly those two entry
  points plus the restore-triggered rebuild.
- Flowfields are derived state (M3a, `src/sim/flowfield.cpp`) rebuilt after every `World` restore,
  and the delta's FORK-clones row is normative: a clone that followed a field would stop being a
  replay, "never".
- Conclusion: M4a does not block the *Marchers*. The M4 dispatch still confirms the disk's reuse
  against the code before authoring its rooms, rather than assuming it.

Dispatched 2026-12-14, written for the owner's review before launch; the AROS parity re-run of the
same gates is M4b (boot-granted), following the M2a/M2b precedent.