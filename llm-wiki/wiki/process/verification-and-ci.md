# Verification and CI plan

> Sources: Engine design rev 5, 2026-10-30; GDD v2, 2026-10-28; M1 host implementation session record, 2026-12-09; M4b Dell run, 2026-12-14
> Raw: [Engine design rev 5](../../raw/engine-design/2026-10-30-engine-design-rev5.md); [GDD v2](../../raw/game-design/2026-10-28-gdd-v2.md); [M1 host implementation session record](../../raw/process/2026-12-09-m1-host-implementation.md); [M4b Dell run](../../raw/process/2026-12-14-m4b-dell-run.md)
> Updated: 2026-12-09

## Overview

Every v2 §8.4 item maps to a harness H1–H8, each with a pass criterion and a known-bad input it must FAIL on: "a check that cannot fail is not a check" (C23). BLOCKED is a distinct state and is never counted as PASS. Every run prints a census of the gates that ran and each gate's return code.

## Harnesses

| # | What | Known-bad |
|---|---|---|
| H1 | Linux build + unit tests (with a UBSan job) | planted off-by-one in the `qdiv` negative test |
| H2 | State-hash replay suite (`kitty-hash`) | a log with one flipped bit |
| H3 | Puzzle solver on all rooms | walled-off goal; a room solvable with fewer verbs than PAR declares |
| H4 | Render CI on host lavapipe, golden compare | planted shader error; golden from a different pin |
| H5 | Validation layers over a 60 s demo | a named VUID, e.g. `VUID-vkCmdCopyImage-srcImageLayout-01917` |
| H6 | AROS cross-build + ABI gates | building against the stale SDK |
| H7 | On-AROS smoke run: hash == Linux, frame == golden, 30-min stability | forced `WaitTOF` path |
| H8 | NVK card-lane run | BLOCKED until the lane reaches present |

## Milestone gates

M0 runs H5, H6 and H7 (no sim yet). M1 runs H1, H2 (Linux side) and H3. M2 runs H7 hash equality on AROS. M3 adds H4 goldens and the first H8 attempt.

## Where M1's gates live (2026-12-09)

| Gate | Command |
|---|---|
| H1 | `make test` (t-sim, t-snapshot, t-input, t-level) |
| H1 UBSan | `make test-ubsan` (t-modplay, t-sim) |
| H2 | `tests/rooms/check.sh` — per room: the solver's log replays through `kitty-hash --verbs` to the solver's hash |
| H3 | `tests/rooms/check.sh` — 12 rooms within par, no verb-shortcut; walled goal and cheese known-bads |
| compiler | `tests/rooms/check.sh` CC.negative (exact Guru lines) and CC.self-load (CRC-32C) |

## Guest runs on the Dell (the delivery recipe, 2026-12-14)

The M4b run's reusable pattern for any H7-style guest run, against the owner's
`dellvm` spike server (agent `e6320` on the Dell E6320):

- One `--put` per file, each sha-verified by the agent, and **each `--put`
  needs its full destination directory made first** (`--exec "MakeDir
  RAM:x/y ALL"`, then the puts) or the agent refuses the temp file. Deploy the
  trees the tests actually read: the rooms, the known-bad fixtures, the golden
  tables, and any directory a test writes into (t-level writes its replay log
  under `build/tests/`, relative to the CWD — a missing directory there fails
  every replay case with the file path in the FAIL line).
- The M2 D103 run shape: a script with `Stack 1048576` (the shell's own 128 KiB
  trips the engine's stack guard), `CD` to the deployed tree root, each binary
  redirecting its own evidence, `Echo "rc=$RC"` after each; the logs are fetched
  *after* the exec returns (a trapped task holds its log open).
- No `--ui-*` job unless the requester state is known: a malformed one poisons
  the job queue until it is quarantined (the M3c lesson). No reboot is needed
  for a put/exec run.
- Evidence discipline: compare the guest's HASH lines against the host's with a
  byte-level `diff`, and keep the first run's noise (missing-file FAILs) out of
  the result — the deployed re-run is the evidence.

See the [M4b Dell run](../../raw/process/2026-12-14-m4b-dell-run.md).

## See Also

- [Renderer](../engine/renderer.md)
- [M1 implementation status](m1-implementation.md)
- [Determinism and snapshots](../engine/determinism-and-snapshots.md)
