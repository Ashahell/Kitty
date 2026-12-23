# M3w the engine plays a room: run, review and commit

> Source: the Vulkan4AROS Claude Code session's review of the Harness2 run, 2026-12-23
> Collected: 2026-12-23
> Published: 2026-12-23

## Run

One run on `nvidia/qwen/qwen4-35b-a3b`, pinned to `a5e868f`, started 2026-12-22 23:45. It ended by
itself in about an hour, 134 messages, with its own census 16 of 16 PASS. It wrote D232 to D236 as
the prompt asks.

## Review

- Read: all of the main.cpp change and most of roomview.cpp. Nothing to fix; committed unchanged.
- One departure, accepted: `room_quads_max` counts wait lines only when the room also has a forkjoin
  gate. Only clones wait, and only such rooms have clones; the prompt's own number for r25 (17)
  needs it.
- Applied to `4c39a49` (after M3v and the r22/r33 PAR change), `tools/gates.sh --patch`: 9 of 9
  PASS, stack included. New suite: t-roomview.
- In the engine: all 22 rooms' `.krpl` logs replayed with `--room --room-log`; each `room_end` has
  win=1 and the hash of its `.hash` file, with 0 validation messages. The rooms r22, r26 and r33 are
  the versions of 2026-12-23.
- Refused with rc 2: a missing room, a bad room, a log of the wrong form, a log without a room, a
  room with --bench.
- Known bad, all caught: verbs of the log not committed, no `r_draw`, gates always drawn closed.
- Pictures of r22, r26 and r43 looked at: walls, goal, gates, pedestal and clone are recognisable.

## Not tested

The windowed run with live keys, and any run on AROS (it builds, aros_lint 0 ERR).

## Push check

With the stack defect gone, main passes all of `tools/gates.sh`. `make gates` runs it, and
`.aros-project` uses it as the audit before a push, in place of `make test` and two AROS builds.
