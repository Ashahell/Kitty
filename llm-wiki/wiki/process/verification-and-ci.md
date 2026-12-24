# Verification and CI plan

> Sources: Engine design rev 5, 2026-10-30; GDD v2, 2026-10-28; M1 host implementation session record, 2026-12-09; M4b Dell run, 2026-12-14; Dell agent / spike-dell diagnosis, 2026-12-19; Opencode wrong-spool diagnosis, 2026-12-20; Review of ba77aa2, 2026-12-20; Basalt rounds and state after M4l, 2026-12-24; M4m on the Dell, 2026-12-24
> Raw: [Engine design rev 5](../../raw/engine-design/2026-10-30-engine-design-rev5.md); [GDD v2](../../raw/game-design/2026-10-28-gdd-v2.md); [M1 host implementation session record](../../raw/process/2026-12-09-m1-host-implementation.md); [M4b Dell run](../../raw/process/2026-12-14-m4b-dell-run.md); [Dell agent / spike-dell diagnosis](../../raw/process/2026-12-19-dell-agent-no-spike-server.md); [Opencode wrong-spool diagnosis](../../raw/process/2026-12-20-opencode-dell-wrong-spool.md); [Review of ba77aa2](../../raw/reviews/2026-12-20-opencode-ba77aa2-review-and-fixes.md); [Basalt rounds and state after M4l](../../raw/process/2026-12-24-basalt-rounds-and-state-after-m4l.md); [M4m on the Dell](../../raw/reviews/2026-12-24-m4m-on-the-dell.md)
> Updated: 2026-12-24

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

### Driving the game on the Dell (2026-12-24)

- Wait until Kitty stands still in the hub before sending FIRE; while she walks it is ignored.
- Quit the game before fetching its log.
- Create the target directory once before `--put`; creating one that exists stops a script.
- One session at a time: ask the other one first, and hand the Dell back clean.

Source: [record](../../raw/process/2026-12-24-basalt-rounds-and-state-after-m4l.md).

### When the Dell's agent never connects (2026-12-19)

The server is the systemd **user** service `spike-dell.service` (spike_server.py on port
9292, bulk 9192, spool `build/dellvm/spool` in `~/Work/Opencode`). Check it first:

1. `systemctl --user status spike-dell.service` — on 2026-12-19 it was
   `inactive (dead)`, `code=killed, signal=TERM`, stopped at 11:52:15 before the Dell was
   rebooted. `Restart=on-failure` does not restart a SIGTERM'd unit.
2. Rule out the rest: `ping 192.168.1.60` (the Dell), the host still at `192.168.1.81`,
   ufw allowing 9292 and 9192 from the Dell. The nft counter on
   `ip saddr 192.168.1.60 tcp dport 9292` shows whether the agent dialed (82 packets that
   day, then no growth: it gave up).
3. Fix: `systemctl --user start spike-dell.service`, confirm a 9292 listener, **then
   reboot the Dell** (or rerun its agent) — an agent that already gave up does not retry.

What sent the SIGTERM is unknown. See the
[record](../../raw/process/2026-12-19-dell-agent-no-spike-server.md).

### Dell commands: always full paths (2026-12-20)

The server's spool is `/home/miller/Work/Opencode/build/dellvm/spool`, because
`spike-dell.service` runs in `/home/miller/Work/Opencode`. A relative
`--spool build/dellvm/spool` run from another folder (such as `~/Work/Kitty`) queues into a
folder nothing reads: every submit times out and `status` prints
`pairs: (none configured — anonymous agents use the default spool)`. On 2026-12-20 this made
Opencode report no Dell session while the Dell was connected. Use:

```bash
cd /home/miller/Work/Opencode
python3 -B build/vm/spike/spike_server.py status --pairs /home/miller/Work/Opencode/build/dellvm/spool/pairs.json
python3 -B build/vm/spike/spike_server.py submit --spool /home/miller/Work/Opencode/build/dellvm/spool --wait 60 --exec "Version"
tail -20 /home/miller/Work/Opencode/build/dellvm/spike.log
```

`status` must list `e6320 ... connected`. Read the live log above, not copies under a run's
`build/*-run/logs/`. Every dispatch prompt that touches the Dell carries these lines. See the
[record](../../raw/process/2026-12-20-opencode-dell-wrong-spool.md).

### Dell ABIv1 stack overflow fix (2026-12-20)

The Dell E6320 (ABIv1) wedged with "stack extends out of range" Software Failure /
Guru Meditation on `RAM:t-snapshot` and `RAM:t-level` — large stack-allocated arenas
that work on Linux (8 MiB default stack) overflow AROS ABIv1's smaller default stack:

- `tests/t-snapshot.cpp`: `SnapStore` is 224 KiB; all 10 stack instances changed to
  `static SnapStore` (BSS)
- `tools/solve.cpp`: `Ctx` in `solve_room_file()` is ~512 KiB (path/cur/thr arrays);
  changed to `static Ctx c` (BSS), matching `g_sess`, `g_memo`, `g_field`,
  `g_stack_worlds` which were already static

Committed as `7aa20f9`. Verified on Dell: t-snapshot 44 checks PASS, t-level passes
on host (234 checks) and on Dell after fix (time-limited by Dell's ~10-minute solve
time, not a crash).

### Dell post-reboot test results (2026-12-20)

After the Dell E6320 was rebooted and the ATCP agent reconnected (session 13/14):

| Test | Result | Checks | Hashes match host |
|------|--------|--------|-------------------|
| t-sim | PASS | 96 | Yes |
| t-snapshot | PASS | 44 | Yes |
| t-input | PASS | 60 | Yes |
| t-level | PASS (host) | 234 | Host only |

t-level passes on host but times out on Dell (~10+ min solve time on dual-core 2010
hardware — hardware performance, not a defect).

> **Status: Disputed**
> The Dell timing claim is not supported. On the host t-level runs in 0.25 s, and earlier Dell
> runs of all 10 suites took 1.5 s to 1.8 s with `Stack 1048576` from a folder holding the room
> files. Opencode ran `RAM:t-level` from the root of RAM: with no Stack command and no room files.
> See the [review](../../raw/reviews/2026-12-20-opencode-ba77aa2-review-and-fixes.md).

### Stale AROS test programs (2026-12-24)

The AROS test objects did not depend on the headers, so an old `input.o` stayed in `t-session`: it passed the lint and
failed 63 of 174 checks on the Dell. The Makefile now has that dependency. If a test fails only on the Dell, compare
its objects with a build from a fresh clone first. On the Dell, `Wait 10 TICKS` returns 20; use whole seconds
([record](../../raw/reviews/2026-12-24-m4m-on-the-dell.md)).

## See Also

- [Renderer](../engine/renderer.md)
- [M1 implementation status](m1-implementation.md)
- [Determinism and snapshots](../engine/determinism-and-snapshots.md)
