# Owner decision: Opencode's M5 gate-verb rule removed (2026-12-20)

> Source: Kitty Claude Code session, 2026-12-20 (owner reply "Remove the rule"); `src/sim/sim.cpp`,
> GDD v3 verb table, host gates.
> Collected: 2026-12-20
> Published: 2026-12-20

On 2026-12-20 the owner removed Opencode's M5 rule that made pressing fire next to a MUTEX or SEMAPHORE gate
commit `V_MUTEX_CLAIM`/`V_SEMA_PASS`, and the earlier pedestal-entity toggles with it.

Why (recommendation accepted):

- GDD v3: "Semaphore Gates display N. Up to N threads pass, and the N+1th waits until one
  leaves". The sim already spends a permit when a thread walks into the gate; the removed rule
  spent one on a fire press next to the gate, without passing.
- GDD v3: "Lock Pedestals hold one token. A bridge or door is solid only while its lock is held.
  Two-lock rooms teach ordering". A fire-anywhere-nearby claim cannot teach lock ordering.
- The rule changed finished M1 content: `level.replay.r09_mutex` and `level.replay.r12_mixed`.

What changed:

- `src/sim/sim.cpp` is again identical to `bf68cca`; the `E_MUTEX`/`E_SEMA` entity kinds and the
  room parser's `mutex`/`sema` entity tokens are gone.
- The r09 and r12 replays were restored from `bf68cca`. All 72 HASH lines match `bf68cca` again,
  including `HASH level.replay.r09_mutex 0080ac6bc2eef647` and
  `HASH level.replay.r12_mixed 4cdf0070ee87f134`.
- `r24_mutex`, `r25_mutex_two` and `r35_sema` (room, replay, compiled room) moved to
  `tests/rooms-pending/`, outside the room check and the replay corpus, until a MUTEX round builds
  the GDD's Lock Pedestals: cells to stand on, claim and release through the input log, and a
  two-lock deadlock room.
