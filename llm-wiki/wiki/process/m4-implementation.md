# M4 implementation status

> Sources: GDD v3 milestone table, 2026-10-31; GDD v2 verb table, 2026-10-28; the Fork/Join decision, 2026-12-13; M4a dispatch prompt, 2026-12-14; the *Marchers* check, 2026-12-14; M4a run, 2026-12-14; M4b Dell run, 2026-12-14; M3b second run and M4b review, 2026-12-14; M4c dispatch prompt, 2026-12-15; M4c run, review and commit, 2026-12-15; Review of ba77aa2, 2026-12-20; Gate-verb rule removed, 2026-12-20; M3u dispatch prompt, 2026-12-22; M3v run, review and commit, 2026-12-23; M3y dispatch prompt, 2026-12-23; M4e dispatch prompt and review, 2026-12-23; M4f dispatch prompt, 2026-12-23; M4f run, review and commit, 2026-12-23; Full screen and main menu, 2026-12-23; M4i dispatch prompt, 2026-12-23; M4i run, finish and commit, 2026-12-23; M4j dispatch prompt, 2026-12-23; M4j run, review and commit, 2026-12-23; Flat first, 3D from Chapter 3 (owner decision), 2026-12-23; M4k dispatch prompt, 2026-12-23; M4k run, review and commit, 2026-12-24; M4l dispatch prompt, 2026-12-24; M4l run, review and commit, 2026-12-24; M4i to M4l on the Dell, 2026-12-24; Owner decisions, 2026-12-24; M4m round, 2026-12-24; M4m on the Dell, 2026-12-24; M4n hints round, 2026-12-24; M4o taps and glide, 2026-12-24; M4p rewind key, 2026-12-24; Arrow keys in 3D (owner decision), 2026-12-24; M4q look 4 speed, 2026-12-24; M4r 3D artwork, 2026-12-24; Exit pad and rooms first (owner decision), 2026-12-25; M5a semaphore rooms, 2026-12-25; M5b finale, 2026-12-25
> Raw: [GDD v3](../../raw/game-design/2026-10-31-gdd-v3.md); [GDD v2](../../raw/game-design/2026-10-28-gdd-v2.md); [the Fork/Join decision](../../raw/project/2026-12-13-fork-join-decision.md); [M4a dispatch prompt](../../raw/dispatch/2026-12-14-m4a-fork-join-prompt.md); [M4a round](../../raw/process/2026-12-14-m4a-fork-join-round.md); [M4b Dell run](../../raw/process/2026-12-14-m4b-dell-run.md); [M3b second run, M4b review](../../raw/reviews/2026-12-14-m3b-second-run-and-m4b-review.md); [M4c dispatch prompt](../../raw/dispatch/2026-12-15-m4c-forkjoin-fix-prompt.md); [M4c run, review and commit](../../raw/reviews/2026-12-15-m4c-run-review-and-commit.md); [M4c on the Dell](../../raw/reviews/2026-12-15-m4c-gates-on-the-dell.md); [Review of ba77aa2](../../raw/reviews/2026-12-20-opencode-ba77aa2-review-and-fixes.md); [Gate-verb rule removed](../../raw/project/2026-12-20-m5-gate-verb-rule-removed.md); [M3u dispatch](../../raw/dispatch/2026-12-22-m3u-lock-pedestals-prompt.md); [M3v run, review and commit](../../raw/reviews/2026-12-23-m3v-clone-locks-run-review-and-commit.md); [M3y dispatch prompt](../../raw/dispatch/2026-12-23-m3y-random-play-prompt.md); [M4e dispatch prompt](../../raw/dispatch/2026-12-23-m4e-chapter-play-prompt.md); [M4e review](../../raw/reviews/2026-12-23-m4e-chapter-play-run-review-and-commit.md); [M4f dispatch prompt](../../raw/dispatch/2026-12-23-m4f-progress-prompt.md); [M4f run, review and commit](../../raw/reviews/2026-12-23-m4f-progress-run-review-and-commit.md); [Full screen and main menu](../../raw/reviews/2026-12-23-m4g-m4h-full-screen-and-main-menu.md); [M4i dispatch prompt](../../raw/dispatch/2026-12-23-m4i-hub-prompt.md); [M4i run, finish and commit](../../raw/reviews/2026-12-23-m4i-hub-run-finish-and-commit.md); [M4j dispatch prompt](../../raw/dispatch/2026-12-23-m4j-iso-prompt.md); [M4j run, review and commit](../../raw/reviews/2026-12-23-m4j-iso-run-review-and-commit.md); [Flat first, 3D from Chapter 3](../../raw/project/2026-12-23-flat-first-3d-from-chapter-3-decision.md); [M4k dispatch prompt](../../raw/dispatch/2026-12-23-m4k-era-prompt.md); [M4k run, review and commit](../../raw/reviews/2026-12-24-m4k-era-run-review-and-commit.md); [M4l dispatch prompt](../../raw/dispatch/2026-12-24-m4l-art-prompt.md); [M4l run, review and commit](../../raw/reviews/2026-12-24-m4l-art-run-review-and-commit.md); [M4i to M4l on the Dell](../../raw/reviews/2026-12-24-m4i-to-m4l-on-the-dell.md); [Owner decisions of 2026-12-24](../../raw/project/2026-12-24-stretch-hub-join-count-rewind-decisions.md); [M4m round](../../raw/reviews/2026-12-24-m4m-owner-decisions-round.md); [M4m on the Dell](../../raw/reviews/2026-12-24-m4m-on-the-dell.md); [M4n hints round](../../raw/reviews/2026-12-24-m4n-hints-round.md); [M4o taps and glide](../../raw/reviews/2026-12-24-m4o-taps-and-glide.md); [M4p rewind key](../../raw/reviews/2026-12-24-m4p-rewind-key.md); [Arrow keys in 3D](../../raw/project/2026-12-24-arrow-keys-in-3d-decision.md); [M4q look 4 speed](../../raw/reviews/2026-12-24-m4q-look-4-speed.md); [M4r 3D artwork](../../raw/reviews/2026-12-24-m4r-3d-artwork.md); [Exit pad and rooms first](../../raw/project/2026-12-25-chapter-5-semaphore-and-order-decisions.md); [M5a semaphore rooms](../../raw/reviews/2026-12-25-m5a-semaphore-rooms.md); [M5b finale](../../raw/reviews/2026-12-25-m5b-finale.md)
> Updated: 2026-12-25

## Overview

M4 is **Chapters 2–3**: the FORK/JOIN chapters at L2/L3, the Window verbs, the disk *Marchers*,
level-upgrade cutscenes, solver-verified rooms (GDD v3's milestone table). The owner's 2026-12-13
settlement moved the player-facing fork wiring to the front of the milestone: the deterministic
core was not the missing piece, the session was. So M4 opens with **M4a**, a host-only slice, and
the chapters and the *Marchers* follow.

## M4a — the session's FORK/JOIN (run 2026-12-14)

M1 shipped the machine; M4a ships the player path. `Session` (in `src/session/`) owns the
`SnapStore` arena and the recording bookkeeping and drives the gestures from the input stream;
`src/sim/`, `src/snapshot/` and `src/include/` are untouched and the host hash baselines are
byte-identical to the pin. While a recording is open the World does not advance (the session is
the loop driver, so the pause is "do not call tick()"), and on the commit the record becomes a
clone through the existing Step-3 path at the fork-moment position, with Kitty continuing from the
fork moment — no rollback of her own inputs. The gestures: a 25-tick fire hold on a forkjoin-gate
room opens the recording, a fire press edge commits it, the 500-tick `ForkRec` cap commits by
itself, and the pie's rewind runs the existing rewind path (a rewind during a recording discards
it). The grammar gained the `forkjoin` gate token (`tools/room_parse.cpp`, additive — the `GateKind`
and the sim's evaluation already existed).

The census: `gates=13 pass=11 fails=2 blocked=0`. Eleven gates PASS — the host suites,
ubsan, lint, the 42 rooms, the hash baselines, **hash equality across fork** (the joined timeline
matches a hand-fed clone tick by tick), **rewind across the fork point**, **the join**, five
known-bad plants proved, the AROS cross-build (no guest boots), and the Vulkan4AROS audit (0
errors). The two FAILs are S0.pin (the previous task's wiki ingest was still uncommitted, so the
tree was not the pin — state, not the round) and S-solver (below).

**The defect the gates caught.** The forkjoin gate can never open: `move_actor` refuses every
actor entry to a closed gate cell, while `gate_open`'s `G_FORKJOIN` case opens only when a live
clone stands exactly on that cell — so the clone can never arrive. `r43_forkjoin` is therefore
unsolvable (`kitty-solve`: `min_ticks=0 status=FAIL`), the test was kept, and the fix is the
owner's decision (`src/sim/` was outside the round's WRITE list): exempt a clone from the
gate-cell block for `G_FORKJOIN` — the barrier is where threads meet. Until then the solver's
fork edges (D127) stay deferred and `r43` stays out of `tests/rooms/` (it is tracked as a
fixture under `tests/session/` since `c55703b`). The AROS parity re-run of the gates ran as
**M4b** on the Dell (below), following the M2a/M2b precedent.

> **Status: Outdated** (2026-12-15)
> The fix is no longer pending: the owner chose M4c on 2026-12-15 and approved the rule ("a clone
> is exempt from the closed-gate block on G_FORKJOIN cells"). M4c fixed it (`dd43462`); r43 is in
> `tests/rooms/`. See below.

The normative semantics are the GDD v2 verb table:

> **FORK** — fork(): a second thread from the current state | Step on a **Fork Pad**: the world
> pauses, and Kitty records a thread of up to 10 s. On commit, a clone replays that thread *on its
> own Core* from the fork moment, while Kitty continues from the same moment | Ch2

> **JOIN** — join / barrier: wait for threads to finish | **Join Gates** open only when every live
> thread has arrived. Arriving threads merge back, and their carried items transfer to Kitty | Ch3

So while a recording is open the World does not advance — the session is the loop driver and simply
does not tick it — and on commit the recorded thread becomes a clone through the existing
`sim_clone_spawn`/`sim_clone_feed` Step-3 path, with Kitty continuing from the same moment. There
is no rollback of the player's own post-fork inputs, and the `fork_base` keyframe outside the ring
holds the fork-moment World.

The round is D121–D129 in the prompt: the session owns the fixed-arena `SnapStore`; FORK opens the
recording and appends every `InputLine`; JOIN spawns and feeds the record as a clone; one recording
at a time (sixteen slots reserved); the gesture layer derived from the input stream; the additive
`forkjoin` grammar token and one new room the solver must solve with exactly one fork; and the
known-bad plants. `src/sim/`, `src/snapshot/` and `src/include/` are not edited — the host hash
baselines prove it. The pie's thread-cycle and the JOIN merge-back are Ch3 chapter content, named
for the next slice.

## The *Marchers* check (2026-12-14, in code, before the dispatch)

The owner's caveat was that the *Marchers*' independence had not been confirmed, so the M4 dispatch
should check rather than assume. The check, in the Kitty tree:

- No *Marchers* code exists — the name appears only in the docs. One field per job site is the
  delta's F2 row: derived integer BFS state rebuilt after every `World` restore, stepping cell to
  cell in entity-ID order.
- The clone/task simulation the disk reuses is `CloneRec` — inside `World`, part of the state hash
  — driven by `sim_clone_spawn`/`sim_clone_feed`. M4a's join adds a *caller* of those two functions
  and no new machinery, so the shared surface is exactly those entry points plus the
  restore-triggered rebuild.
- The delta's FORK-clones row is normative: a clone that followed a field would stop being a replay
  of what the player did — "never".

**Conclusion: M4a does not block the *Marchers*.** The M4 dispatch still confirms the disk's reuse
against the code before authoring its rooms, rather than assuming it. See
[Splat maps and flowfields](../engine/splat-maps-and-flowfields.md) and
[Determinism and snapshots](../engine/determinism-and-snapshots.md).

## M4b — the Dell run (2026-12-14): the M4a gates, AROS-verified

The guest re-run the M4a report planned, on the Dell E6320 (agent `e6320`) through the
owner's live `dellvm` lane. **Identical on both platforms**: t-sim (96 checks), t-snapshot
(44), t-input (60), t-level (234), t-flowfield (93) and the M4a t-session (36) all pass with
byte-identical HASH lines — `diff` of the guest's lines against the host's is empty for every
suite. Hash equality across fork, the rewind across the fork point and the join hold on AROS,
which is the cross-platform half of the owner's M4a gates; the `forkjoin_defect` case passes on
the guest too, so the defect is deterministic on both platforms. The first execution ran before
the room and golden trees were deployed and failed on missing files (the tests' own FAIL lines
name the paths); the deployed re-run is the evidence.

One real guest failure, and it is not this round's: **t-save** fails with
`checks=156 fails=108` from a `std::system("rm -rf … && mkdir -p …")` line in the test —
a POSIX shell line that does not exist on AROS. That is precisely what M3b's S-save gate
demands be removed, so this is first guest-run evidence for the M3b round. See
[M3 implementation status](m3-implementation.md).

> **Status: Outdated** (2026-12-14)
> The M4b record said M3b "has never run". By then M3b had run twice, both 12/12; the second
> patch is verified (`t-save checks=182 fails=0`, no `system(`) but its t-save has not run on the
> Dell yet (M3b second run and M4b review, 2026-12-14).

The review re-compared the guest's 58 HASH lines with the host's: identical.

## M4c — the forkjoin gate fix (committed `dd43462`, 2026-12-15)

Offered M4c or Hub v0, the owner chose **"M4c forkjoin fix (Recommended)"**, approving the sim
rule. The round is host-only (`BOOTS GRANTED: 0`), pinned at `a6e253d`, sent to OpenCode through
the Kitty Harness2 launcher on `nvidia/stepfun-ai/step-5-preview`, output to `build/m4c-run`.

- **D130** — in `move_actor`, a clone moving onto a `G_FORKJOIN` cell is not blocked by the closed
  gate; the player still is, and no other gate kind or rule changes.
- **D131** — the solver's FORK/JOIN edges (M4a's deferred D127): the 25-tick fire hold, a bounded
  recorded thread, the commit; the successor computed by the session's own code; the solution log
  is the session-level input stream, pause lines included.
- **D132** — `kitty-hash --session` replays a log through `session_tick`, closing M4a's
  replay-currency gap; the default mode is unchanged.
- **D133** — `t-session`'s `forkjoin_defect` case becomes `forkjoin_join` (the room is won), plus
  player-still-blocked and dead-clone cases and five known-bad plants.
- **D134** — `r43_forkjoin` moves into `tests/rooms/` with its PAR from the solver (exactly one
  fork); `check.sh` derives the census from the room count.

The prompt requires the relevant skills, both llm-wikis, the design sources, web research with
citations where those fall short, and the Vulkan4AROS audit as gate S-v4a (baseline `0 error(s),
0 warning(s)` at `6b4954b2`). 12 gates; the key ones: every HASH line byte-identical except the
replaced `t-session` lines, `CENSUS rooms pass=45`, r43 solved with one fork, and the session
replay equal to the plain replay on all 12 fork-free rooms.

**The run and the review.** The run hit the Harness2 limit after its gates, before its report:
`gates=12 pass=11 fails=1`. The FAIL was S-hash: besides the replaced cases, `join_spawn`,
`forkhash` and `join_limits` changed hash. The review applied only D130 to the base and got
exactly those hashes — they run in r43, where clones now enter the gate — so the gate's
exception was too narrow, not the code wrong. Three review fixes went in with the round: r43's
PAR verbs (1 → 2: V_FORK_COMMIT and V_JOIN_WAIT, matching every other room's PAR = solver
minimum, so `PAR 130 2 1`); the replay generator and the AROS run script now replay a forkjoin
room with `--session` (the plain replay of r43 is never won, `win=0`); and the forkjoin-room test
matches a GATE line only. On main: `t-session checks=44 fails=0`, `CENSUS rooms pass=45 fails=0
blocked=0`, the AROS targets pass. Committed as `dd43462`, with r43's corpus files as `161f5cf`.

Limit to know: the solver forks only from a cell next to the gate, with a thread of at most 4
macro moves, while the session lets the player fork anywhere; r43's minimum is under those
limits.

### M4c on the Dell (2026-12-15)

The M4c gates ran on the Dell E6320 (ABI 1) from `main` at `a2ab180`, in `RAM:m4c/`, no reboot.
All seven suites passed with the host's counts (t-session `checks=44 fails=0`, t-save
`checks=182 fails=0`), all 15 replays passed, r43_forkjoin with `--session`, and the flipped log
was refused (rc=1). Dell against Linux: `CENSUS h7 pass=75 fails=0 blocked=2` (the 2 are the
STAMP lines only the VM lane writes). So D130's clone exemption, the r43 win and the solver's
replay give the same hashes on real hardware.

Found on the way: the committed `tests/aros/run_m2.aros` had no r43 line (last generated at
`b5fc658`); regenerating it with `gen_run_m2.sh` adds the `--session` line. The spike server's
`--put-tree` fails on the Dell (`tar: object not found`); single `--put`s work.

## M4d — Window verbs, Marchers disk, level-upgrade cutscenes, L2/L3 rooms (committed `2d505e1`, 2026-12-19)

Owner decision from dispatch `raw/dispatch/2026-12-19-m4d-window-verbs-marchers-prompt.md`.

**D193 — Window module**: `src/window/window.{h,cpp}`. Pie menu modal overlay with FORK/JOIN/REWIND
verbs on a 320×256 logical grid (triangle layout at 90°/210°/330° positions). `pie_key` handles
Up/Down/Left/Right cycling + fire press commit + ESC close; `pie_frame` builds backdrop + center dot
+ item quads using the same UiFrame/UiQuad system as M3o menu. Logs `pie=open/close` and
`pie_verb=<n>`.

**D194 — Marchers disk (FF #1122)**: `src/disk/marchers.{h,cpp}`. Walking-crowd job assignment disk
reusing the clone/task sim. `MarchersState` with up to 4 job sites and 16 agents; each agent walks
to its assigned site via step-towards-target movement. Renders sites as 16×16 quads (palette 4) and
agents as 8×8 dots (palette 7 working / 13 idle). Integrated into `disk_tick`/`disk_render` via
`DISK_MARCHERS` kind.

**D195 — Level-upgrade cutscenes**: `tests/seq/ch2_upgrade.kseq` (L1→L2) and
`tests/seq/ch3_upgrade.kseq` (L2→L3). Each 400 ticks (8s) with SUB/CAM/LOOK/CLEAR cues, parsed by
the M3q cutscene player (`seq_parse_file`). ch2_upgrade upgrades look to L2 (Workbench 2.x), ch3_upgrade
to L3 (MagicWB-style 8-color).

**D196–D197 — L2/L3 solver-verified rooms**: Six rooms under `tests/rooms/`, all pass `kitty-solve`
(status=PASS, min_forks≥1):
- `r21_fork_intro` — L2/Ch2 first FORK room (PAR 130, 1 verb, 1 fork)
- `r22_fork_puzzle` — L2/Ch2 two-fork puzzle (PAR 180, 4 verbs, 2 forks)
- `r23_fork_timing` — L2/Ch2 timed FORK under 500-tick cap (PAR 250, 2 verbs, 1 fork)
- `r31_join_intro` — L3/Ch3 first JOIN room (PAR 130, 2 verbs, 1 fork)
- `r32_join_wait` — L3/Ch3 JOIN wait room (PAR 200, 2 verbs, 1 fork)
- `r33_join_merge` — L3/Ch3 JOIN merge with two gates (PAR 300, 4 verbs, 2 forks)

**D198 — Pie menu wired into main loop**: `src/app/main.cpp` gains `Pie` state + `pie_poll` event
handler; `RunArgs` gains `pie` and `session` pointers; pie_poll feeds platform key events into
`pie_key` and dispatches committed verbs (PIE_FORK → `session_fork_open`, PIE_JOIN → `session_join`,
PIE_REWIND → `session_rewind`) to the existing M4a session module.

**D199 — Hub v0 (M3's first flowfield reader)**: `src/hub/hub.{h,cpp}` integrated into the engine
loop via `RunArgs` (`hub`/`hf`/`hd` pointers); `hub_frame` builds UI quads for places (palette 4
squares) and residents (palette 7 walking / 13 dwelling dots); `menu_poll`/`run_seconds` toggle
hub open with the `h` key; `hub_tick` drives resident movement when `in_hub` is true. The hub uses
the flowfield cache built by `hub_fields_build`/`hub_init` from the hub .room file.

**Gates**: `make test` (20 suites) PASS; `make test-ubsan` PASS; `build/tools/kitty-lint src` PASS;
72 HASH lines byte-identical to `bf68cca`; `make aros` + six `aros-m*` targets PASS (12 `aros-gates`
lines at `und=0 r12=0`); Vulkan4AROS audit 0 errors.

## M4e — chapter play and the hub screen (landed 2026-12-23)

Dispatched on the local `basalt/qwen4`, pinned to `cd57cea`, host only
([prompt](../../raw/dispatch/2026-12-23-m4e-chapter-play-prompt.md)).

- **D249:** a chapter file names a chapter and lists 1 to 32 room files; `chapter_parse_file` reads it.
  `data/chapters/ch1.chapter` lists r01 to r12.
- **D250:** `--chapter FILE` plays the rooms in order. Fire goes on after a win and starts the room again
  after a loss; a fire held since before the win counts for nothing. Every room is opened once before
  the window opens, so a bad one ends the run with rc 2.
- **D251:** the hub draws (it was black), shows an open menu, and steps once per tick; in a window its
  residents had moved once per loop pass.
- **D252:** a changed header rebuilds the test objects.
- **Landed** ([review](../../raw/reviews/2026-12-23-m4e-chapter-play-run-review-and-commit.md)): two review
  fixes (a room file that goes away during play; parser line numbers). All 10 gates pass, and all twelve
  ch1 rooms were played in one go with injected keys. Not tested: a physical keyboard, and AROS.
- Saving progress landed with M4f, entering chapters from the hub with M4i.

## M4f — saved progress (landed 2026-12-23)

Dispatched on the local `basalt/qwen4`, pinned to `4058581`, host only
([prompt](../../raw/dispatch/2026-12-23-m4f-progress-prompt.md)). The engine uses the two-slot save of M3a and M3b
for the first time.

- **D253:** `Progress.flags` has 12 bits for each of ch1 to ch5, by the room's position in the chapter
  file; bits 60 to 63 stay free for the story. Reordering a chapter's rooms would mix up old saves.
- **D254:** a won room is saved at once, and `--chapter` starts at the first room not won yet, or at the
  first room when all are won. The save root is `PROGDIR:` on AROS and the working folder on Linux, or
  `--save-root DIR`. A save that does not read is logged, and the chapter starts at its first room.
- **Prototype:** all 10 gates pass; the round's gate fails on `main` and on three broken copies.
- **Landed** ([review](../../raw/reviews/2026-12-23-m4f-progress-run-review-and-commit.md)): nothing to fix, all
  10 gates pass, and Chapter 1 resumed correctly after room 5 and after room 9.

## M4g and M4h — full screen and the main menu (landed 2026-12-23)

Built in the session, on the owner's decisions of 2026-12-23
([record](../../raw/reviews/2026-12-23-m4g-m4h-full-screen-and-main-menu.md)).

- **D255 to D257:** full screen is the default: one borderless screen for the whole game, with a window as
  an option or fallback. The design's one Screen per room, title bar and depth gadget are not built. A
  run ends only when the player quits, and a game that is behind skips pictures, not ticks.
- **D258 to D260:** the menu takes the mouse (the right button opens it), the pointer is hidden during play,
  "ESC: MENU" shows for a room's first four seconds, and Kathy sits behind the menu in the era's style.
- **D261:** up, down, left, right, fire and restart can be changed; the menu itself always takes the arrows,
  Space and Esc.
- **D262:** three saved games, saved automatically; M4f's saves are slot 1.
- **D263:** Continue, Load game, New game, Controls, Settings, Quit game. Load and New need a chapter.
- **On the Dell:** all of it works. The default look runs at 34 fps in a window and 32 full screen, the L4 look at
  19 and 12. In one run the menu opened and closed twice too often; it did not happen again.
- **Open:** the hidden pointer is not confirmed by eye; saving to the hard disk, a damaged save and a
  physical keyboard are untested on AROS; a joystick cannot open the menu.

## M4i — the whole game, entered from the hub (landed 2026-12-23)

The Basalt run came back empty (too large a task for one dispatch), so the round was finished in the
session ([record](../../raw/reviews/2026-12-23-m4i-hub-run-finish-and-commit.md)).

- **D264:** chapters 2 to 4 exist, three rooms each; a chapter opens when every room of the one before is won.
- **D265:** Kitty walks in the hub, and FIRE at an open building enters its chapter; closed ones are dark.
- **D266:** a start without options plays the game: chapter 1 for a new player, the hub with saved progress.
  A chapter's end leads back to the hub.
- **D267:** the menu's WORKBENCH row leads from a room to the hub.
- **On the Dell (2026-12-24):** plain start, hub, chapters and WORKBENCH row all work ([record](../../raw/reviews/2026-12-24-m4i-to-m4l-on-the-dell.md)).
- **Open:** the hub is still coloured squares; no joystick play.

## M4j — the rooms in isometric 3D (landed 2026-12-23)

Sent to `basalt/qwen4` at `ffb0cf7` ([prompt](../../raw/dispatch/2026-12-23-m4j-iso-prompt.md)); landed as
the model wrote it ([review](../../raw/reviews/2026-12-23-m4j-iso-run-review-and-commit.md)).

- **D268, D269:** a pure module, `src/roomiso`, turns the World into the room's vertices and draws. The camera
  stays fixed; the room is scaled and moved to fit it. Front walls are low, so they do not hide the puzzle.
- **D270:** shown only with `--iso`; without it nothing changes.
- **D271:** its test, `t-roomiso`.
- **Checked:** all 10 gates; 4846 frames equal to the prototype's; five broken modules caught. Works on the Dell ([record](../../raw/reviews/2026-12-24-m4i-to-m4l-on-the-dell.md)).
- **D272, the owner's decision (2026-12-23):** 3D comes with the timeline: flat rooms in Chapters 1 and 2,
  isometric 3D from Chapter 3 ([decision](../../raw/project/2026-12-23-flat-first-3d-from-chapter-3-decision.md)). The game does this since
  M4k; the flat view has artwork since M4l. `--iso` stays for testing.
- **Decided later (D288):** the arrow keys in 3D stay as they are. The hub is 3D from the start (D282).

## M4k — look and view follow the chapter (landed 2026-12-24)

Sent to `basalt/qwen4` at `b4a8088` ([prompt](../../raw/dispatch/2026-12-23-m4k-era-prompt.md)); landed
with one comment corrected ([review](../../raw/reviews/2026-12-24-m4k-era-run-review-and-commit.md)). Works on the Dell ([record](../../raw/reviews/2026-12-24-m4i-to-m4l-on-the-dell.md)); a package needs `build/look`.

- **D273:** `r_relook` changes the look of a running renderer between two frames; window and swapchain stay.
- **D274:** in the game, chapter n has look n, and rooms are 3D from chapter 3 on (D272). The hub has the look of
  the last chapter finished and stays flat for now. `--look` and `--iso` still force theirs.
- **Later:** the era palettes, with the flat view's artwork (done for Chapters 1 and 2 in M4l).

## M4l — artwork for the flat rooms (landed 2026-12-24)

Sent to `basalt/qwen4` at `523719c` ([prompt](../../raw/dispatch/2026-12-24-m4l-art-prompt.md)); landed as the model wrote it
([review](../../raw/reviews/2026-12-24-m4l-art-run-review-and-commit.md)).

- **D275, D276:** a pure module, `src/roomart`, draws a flat room with shapes in the era's colours.
- **D277:** `r_append_quads` takes any number of quads; `r_set_era` puts the era's colours in slots 16 to 31, so
  the built-in 0 to 15 keep their meaning.
- **D278:** the game uses it for the flat rooms of Chapters 1 and 2.
- **On the Dell** (drawn by the processor, [record](../../raw/reviews/2026-12-24-m4i-to-m4l-on-the-dell.md)): Chapter 1 runs at 33.7 fps, a 3D room at 39.8 in look 3 and
  21.4 in look 4; a change of look takes 10 to 29 ms.
- **Open:** looks 2 and 3 fill only two thirds of a 768-line screen, because they scale in whole steps; the hub's
  artwork; era colours for Chapter 3 on; a proper Kitty in 3D.

## M4m — the owner's four decisions (built 2026-12-24)

- **D279:** looks 2 and 3 stretch to the full height when whole steps would leave them clearly smaller.
- **D280:** a rewind also redoes joins, forks and the player's verbs, from a journal in the Session.
- **D281:** `n=` on a forkjoin gate asks for that many clones, shown by marks over it. Room `r34_join_two` uses it.
- **D282:** the hub is 3D, with four different buildings.
- **On the Dell (2026-12-24):** all four decisions work ([record](../../raw/reviews/2026-12-24-m4m-on-the-dell.md)). `t-session` has 0 fails and its 19 hashes equal
  Linux. Looks 2 and 3 fill the height and run at 32.3 to 35.2 fps, slower than before; look 4 stays near 21.
- **Decided later:** the rewind got its key in M4p; the arrow keys in 3D stay as they are (D288, [record](../../raw/project/2026-12-24-arrow-keys-in-3d-decision.md)).

## M4n — hints in the rooms (built 2026-12-24)

- **D283:** a room's `HINT` line shows at the bottom while the room is played. Seven rooms have one, the first that need
  each move. While recording, it says how to stop.
- **D284:** when a room is over, that line says what FIRE does. FIRE also restarts a room opened alone.
- **Checked:** all 9 gates and the live gates; hashes and replays unchanged ([record](../../raw/reviews/2026-12-24-m4n-hints-round.md)). Not run on AROS yet.

## M4o — every tap is a step, and gliding (built 2026-12-24)

- **D285:** a tap shorter than 0.16 s used to do nothing. Now every press of an arrow is at least one cell; up to three
  taps wait. Only the live keys changed: the World's rules, the logs and the replays are as they were.
- **D286:** Kitty and the clones glide between cells in the picture. Replays of a log are still drawn on whole cells.
- **Checked:** the 9 gates, the live gates and a new one with short taps ([record](../../raw/reviews/2026-12-24-m4o-taps-and-glide.md)). Not run on AROS yet.

## M4p — a key for the rewind (built 2026-12-24)

- **D287:** Backspace goes one second back per press, also out of a recording and after a loss or a win. The key can be
  changed under CONTROLS. A rewind now reaches the room's start.
- **Checked:** the 9 gates and a live gate ([record](../../raw/reviews/2026-12-24-m4p-rewind-key.md)). Not run on AROS yet.

## M4q — look 4 draws faster (built 2026-12-24)

- **D289:** the palette and fog colours are converted to linear light once a frame, not for every pixel.
- **D290:** a frame is copied back to memory only in a run with `--dump`.
- **Result:** about 20% less time per frame in look 4 on the owner's PC, the same picture. The linear enlargement, the
  largest single cost, stays.
- **Checked:** the 9 gates, and old against new pictures in all rooms ([record](../../raw/reviews/2026-12-24-m4q-look-4-speed.md)).
- **On the Dell** it crashed at startup because of a stale `solve.o` in the incremental AROS build, not because of M4q.
  The Makefile now rebuilds it when a header changes. With that fixed, look 4 went from 21.4 to 24.9 fps there and look 3
  from 32.3 to 33.0, with the same picture. Send `kitty` and `FS_lit.spv` together.

## M4r — artwork for the hub and the 3D rooms (built 2026-12-24)

- **D291:** the 3D rooms and the hub are drawn with shapes, in the colours of their era: a foundry for Chapter 3, a garden
  for Chapter 4, a small town for the hub that changes with each finished chapter. Without a palette they stay plain.
- **Checked:** the 9 gates; flat rooms and menu unchanged ([record](../../raw/reviews/2026-12-24-m4r-3d-artwork.md)).
- **Cost:** about 17% more time a frame in look 4 and 23% in look 3 on the PC. Not measured on the Dell.
- **Approved** by the owner on 2026-12-24. Kitty in 3D came with M4s.

## M4s — Kitty in 3D (built 2026-12-24)

- **D292:** the 3D rooms and the hub draw the cat of the splash instead of the blocky placeholder. She looks where she walks,
  moves her legs, blinks, and stands on pedestals. Clones are grey with their stripe's colour. A loaded skin still replaces her.
- **Checked:** the 9 gates and the live gates M4i to M4p, two of them with new expectations
  ([record](../../raw/reviews/2026-12-24-m4s-kitty-in-3d.md)).
- **Cost:** about 4% more time a frame in look 3 and 2 to 3% in look 4 in the hub on the PC. Not measured on the Dell.
- **Approved** by the owner on 2026-12-24. **Open:** clones are solid, not dithered or half transparent.

## M5a — the semaphore rooms and the way into Chapter 5 (built 2026-12-25)

- **D293:** a semaphore with an exit pad counts places: entering takes one, the pad gives it back (the owner's rule).
- **D294:** GDD v3's Fork Pad: in a room that has one, a recording starts only there.
- **D295 (replaced by D318, M5l):** Chapter 5 is drawn in four regions with the colours of Chapters 1 to 4, all in look 4. The art bible's regions
  at their own resolution are not built.
- **Rooms:** r51 to r54; the hub has a fifth place, "heart", that opens after Chapter 4.
- **Checked:** the 9 gates and the live gates M4i to M4p without M4m ([record](../../raw/reviews/2026-12-25-m5a-semaphore-rooms.md)).
- The owner looked at it on 2026-12-25; the rooms stay as they are. Not tried on the Dell.

## M5b — the last room, the warm reboot and the credits (built 2026-12-25)

- **D296:** a sharper solver for rooms with a semaphore or a counted join gate; the known shortest wins are the same.
- **D297:** r55_finale: two numbered locks, two places, two clones.
- **D298, D299:** after it the warm reboot, then the credits over the hub. FIRE skips.
- **Checked:** the 9 gates and the live gates M4i to M4p without M4m ([record](../../raw/reviews/2026-12-25-m5b-finale.md)).
- **Open then:** FORBID in the last room, the failed swarm, the README and the Contribs of GDD v3 3.3: see M5c.

## M5c — the story around the last room (built 2026-12-25)

- **D300:** a keyboard node, where a hold is FORBID, and a guard in r55_finale that needs it.
- **D301, D302:** before the last room, once in a saved game: the swarm that fails, the Archivist's README, the Contribs.
- **D303:** the credits roll instead of showing cards.
- **Checked:** the 9 gates and the live gates M4i to M4p without M4m ([record](../../raw/reviews/2026-12-25-m5c-story-of-the-finale.md)).
- **Open:** the owner has not looked at it; not tried on the Dell.

## M5d — music for the story and the ending (built 2026-12-25)

- **D304:** `data/music/ending.mod`, made by `tools/gen_ending_mod.py`, plays in the scenes around the last room, in step with
  them ([record](../../raw/reviews/2026-12-25-m5d-sound-of-the-ending.md)).
- The music alone played on the Dell without errors, and the owner heard it there (2026-12-25).
- The owner approved the music on 2026-12-25.
- **Open:** the game with it did not run on the Dell yet.

## M5e — theme music for the splash screen (built 2026-12-25)

- **D305:** the music player knows the classic ProTracker effects (arpeggio, slides, vibrato and more).
- **D306:** `data/music/theme.mod`, made by `tools/gen_theme_mod.py`, plays on the splash. The game started without arguments now
  shows the splash of its era until a key ([record](../../raw/reviews/2026-12-25-m5e-splash-theme.md)).
- **Checked:** the 9 gates and the live gates M4g to M4p without M4m.
- The owner approved the theme on 2026-12-25.
- **Open:** not tried on the Dell; on `main` since `8be5b06`.

## M5f — FIRE jumps the block by itself (built 2026-12-25)

- **D307:** the owner could not get past the block in room 3: the arrow had to follow FIRE within about 0.15 s. Now FIRE beside a
  block carries Kitty over it. Only the live keys changed ([record](../../raw/reviews/2026-12-25-m5f-fire-jumps-the-block.md)).
- **Checked:** the 9 gates and the live gates M4g to M4p without M4m. On `main` since `8be5b06`.

## M5g — the game says what its goal is (built 2026-12-25)

- **D308:** a fresh game opens with two pages: the ring of five modules that wait for each other, and what Kitty is to do.
- **D309:** a page when a Core is begun, and one when its module is free.
- **D310:** the hub's door names the Core and the module; room 1 says where to walk; a win says how many rooms are done
  ([record](../../raw/reviews/2026-12-25-m5g-the-goal-of-the-game.md)).
- **Checked:** the 9 gates, the live gates, and a new one, `m5g_story_gates.sh`.
- The owner found the problem it tells fine, and asked for Kathy and more backstory: M5h.

## M5h — Kathy, and a backstory that can grow (built 2026-12-25)

- The player is Kathy, and the game is meant to be long ([decision](../../raw/project/2026-12-25-player-is-kathy-and-long-game.md)).
- **D311:** the story's pages are data, `data/story/core_awakening.story`; more pages need no code. The opening has six pages, every
  Core one of its own before its goal ([record](../../raw/reviews/2026-12-25-m5h-kathy-and-the-backstory.md)).
- **Checked:** the 9 gates, the live gates and `m5g_story_gates.sh`.
- **Open:** not on the Dell; on `main` since `8be5b06`.

## M5i — the notes of C (built 2026-12-25)

- The old notes are by C, who is mysterious; the story hints that he is a developer ([decision](../../raw/project/2026-12-25-c-wrote-the-old-notes.md)).
- **D312:** a `note` page, and five notes, one per Core ([record](../../raw/reviews/2026-12-25-m5i-the-notes-of-c.md)).
- **Checked:** the 9 gates, `m5g_story_gates.sh`, M4i and M4k.
- **Open:** the owner has not read the notes; not on the Dell; on `main` since `8be5b06`.

## M5j — Frederick and Boing! (built 2026-12-25)

Frederick stands on his dock in the hub (D313), the Boing! floppy lies in r11 (D314), he talks about it (D315) and starts the game (D316). Kathy has
long hair and wider shoulders everywhere. The owner approved Frederick's drawing. Built and tested, on `main` since `21722c3`, not on the Dell
([record](../../raw/reviews/2026-12-25-m5j-fred-and-boing.md)).

## M5k — the hub is a village (built 2026-12-25)

Streets, houses, a canal and a quay around the square, from a map in `village.hub`; the view follows Kathy (D317). Built and tested, on `main`
since `21722c3`, not on the Dell ([record](../../raw/reviews/2026-12-25-m5k-the-village.md)).

## M5l — the SMP Heart is a stone hall (built 2026-12-25)

Brick walls, floor slabs, a turning portal and its light, after a picture Glimmer drew for Vulkan4AROS (D318). The owner approved the look. Built and tested, on `main`
since `21722c3`, not on AROS ([record](../../raw/reviews/2026-12-25-m5l-the-hall-of-the-heart.md)).

## M5m — the town in the look of the Heart (built 2026-12-25)

The village's last style has the hall's stone, brick, wood and light, and the Heart in the square is a portal in every style (D319). Built and
tested, on `main` since `21722c3`, not on AROS ([record](../../raw/reviews/2026-12-25-m5m-the-town-like-the-heart.md)).

## M5n — the town in detail (built 2026-12-25)

The village's last style has leafy trees, bent roofs, round figures and soft light (D320); the owner keeps it after Chapter 4. Built and tested,
on `main` since `21722c3`, not on AROS ([record](../../raw/reviews/2026-12-25-m5n-the-town-in-detail.md)).

## M5o — surface detail in the town (built 2026-12-25)

Walls, roofs, wood and ground of that town have textures with relief, made in the shader (D321). Built and tested, on `main` since `21722c3`, not on
AROS ([record](../../raw/reviews/2026-12-25-m5o-surfaces-of-the-town.md)).

## M5p — scales and hair (built 2026-12-25)

In that town Frederick has scales and rayed fins and Kathy has strands of hair, made in the shader and moving with them (D322). Built and tested,
on `main` since `21722c3`, not on AROS. The small Kathy stays blond (owner's choice). Record: [M5p](../../raw/reviews/2026-12-25-m5p-scales-and-hair.md).

## M5q — a harder room 2, a new font, multiple Cores (built 2026-12-25)

Room 2 is `r02_gaps` with two guards (D323), the font is new and easier to read (D324), and the story no longer counts the Cores (D325).
Of two arrows held, the last one pressed wins (D326); when all are up, no taps wait (D327, changes D285).
Room 7 is `r07_one_pass`, green gates show their passes, and a jump is seen (D328). Room 8 is
`r08_zigzag`, and the player is told when she is shut in and how to go back (D329). Nine lives for each chapter (D330). Doors say what they do, and a new room 10 (D331, D332). Guards turn at a wall a door puts down (D333). Built and tested, on `main` since `865b978`, not on AROS. Record: [M5q](../../raw/reviews/2026-12-25-m5q-room-2-font-and-cores.md).

## M5r — a real Boing! ball and the first boss (built 2026-12-25)

Boing! looks like the demo and states its goal, and Frederick starts a found disk at once (D334). The story says "core components" for Exec and
the others. Chapter 1 ends with a boss, Level Seven: an interrupt that Forbid does not stop, and that only a falling wall hits (D335); a lost fight can be undone (D336), and shutting the boss in wins too (D337); its guard is a fifth slower (D338). There Kathy can pounce: on the guard, and on the boss while a wall has it dazed (D339). All story pages and notes look like README files of the 1980s (D340). Built and
tested, on `main` since `865b978`, not on AROS. Record: [M5r](../../raw/reviews/2026-12-25-m5r-boing-and-the-first-boss.md)

## M5s — the story's pages grow with the chapters (built 2026-12-25)

Chapter 1 keeps the README of the 1980s; the pages of Chapters 2 to 5 are a Workbench 2 help window, a web page of the 1990s, a document
viewer and a dark page of today, with a second, smooth lettering (D341). The owner approved the looks. Built and tested, on `main` since `ce91ed7`, not on AROS. Record:
[M5s](../../raw/reviews/2026-12-25-m5s-pages-grow-with-the-chapters.md)

## M5t — Kathy's outline through the houses (built 2026-12-26)

Houses and trees in the village no longer sink; where one hides Kathy, her outline shows through, a lighter or darker shade of what hides her,
in all styles (D342, D343). The owner approved it. Built and
tested, on `main` since `ce91ed7`, not on AROS. Record: [M5t](../../raw/reviews/2026-12-26-m5t-her-outline.md)

## M5u — Two timing faults in showing the picture (built 2026-12-26)

The window's image now waits for the acquire, and the picture for the black before it (D344). Built and tested, on `main` since `ce91ed7`, not on
AROS. Record: [M5u](../../raw/reviews/2026-12-26-m5u-showing-the-picture.md)

## M5v — Level Seven: the green x and a longer rest (built 2026-12-26)

The asked door's x turns green while its wall would hit the boss (D345); after going back in time the boss rests four seconds (D346). Built
and tested, on `main` since `ce91ed7`, not on AROS, not played by hand yet. Record: [M5v](../../raw/reviews/2026-12-26-m5v-level-seven-green-x.md)

### M5w: a rough digging game (2026-12-26)

Three small levels and Level Seven as a digging game, started with `kitty --dig`; the present fight stays (D347). Built and tested, not pushed yet,
not on AROS, not played by hand yet. Record: [M5w](../../raw/reviews/2026-12-26-m5w-digging-rough-version.md)

### M5x: the digging game built out (2026-12-26)

The owner called M5w fun. Seven levels, a second half for the boss (D348), sounds (D349). Built and tested, not pushed yet, not on AROS,
not played by hand yet. Record: [M5x](../../raw/reviews/2026-12-26-m5x-digging-built-out.md)

### M5y: the digging boss in room 12 (2026-12-26)

Chapter 1's last room is now the digging Level Seven, with the chapter's lives (D350). Built and tested, not pushed yet, not on AROS,
not played by hand from the chapter yet. Record: [M5y](../../raw/reviews/2026-12-26-m5y-digging-boss-in-room-12.md)

### M5z: Level Seven's floppy, Frederick's shelf (2026-12-27)

The boss leaves the digging game's floppy; Frederick has a shelf to choose from, and Boing! no longer starts over after a win (D351). Built and
tested, not pushed yet, not on AROS. Record: [M5z](../../raw/reviews/2026-12-27-m5z-level-sevens-floppy.md)

### M6a: draft 2's names, pages and notes (2026-12-27)

Chapters 1 to 5 tell storyline draft 2 in the old rooms (D352). The owner approved the text. Built and tested, not pushed yet, not on AROS.
Record: [M6a](../../raw/reviews/2026-12-27-m6a-names-and-pages-of-draft-2.md)

### M6b: The Screens, a rough version (2026-12-27)

Seven puzzles with windows and a sliding screen, on their own with `--screens` (D353), and H for a hint (D354). Intuition sleeps, so Kathy pushes everything by hand, until it wakes after the last level (D355). Built and tested, not pushed yet, not on AROS.
Record: [M6b](../../raw/reviews/2026-12-27-m6b-the-screens-rough-version.md)

### M6c: The Lost Clicks, a rough version (2026-12-27)

Three levels in the spirit of Lemmings, on their own with `--clicks` (D356): Kathy gets clicks and key presses to the right program, which is Intuition's own work. Meant for Chapter 2;
after the owner's first try with a queue, a circle warning, a clearer bottom line and a calmer start (D357), and with a boss, The Pointer (D359). The Screens is set aside for Chapter 4. Built and tested, not pushed yet, not on AROS.
Record: [M6c](../../raw/reviews/2026-12-27-m6c-the-lost-clicks.md)

### M6d: The Lost Clicks is Chapter 2 (2026-12-27)

Chapter 2 opens The Lost Clicks from the shop, level by level, with a save after each, pages before the first level and the boss, and the floppy FF 1123 for Frederick's shelf (D362). Six levels and the boss; levels 4 to 6 each add a rule (D363).
Built and tested, not pushed yet; not run on AROS or the Dell.

Record: [M6d](../../raw/reviews/2026-12-27-m6d-the-lost-clicks-is-chapter-2.md)

### M6e: The Beam, a rough version (2026-12-28)

Chapter 3's game: Kathy falls through the picture ahead of the beam that draws it (`src/disk/beam.cpp`, `--beam [1-4]`, D367), and its boss, Copper Run (`src/disk/copper.cpp`, D369). The game no longer
counts rooms for the player; save slots show the chapter (D366). Not in the story yet.

Record: [M6e](../../raw/reviews/2026-12-28-m6e-the-beam-rough-version.md)

## M5 — Chapters 4–5 + finale (started `44f8fd7`, 2026-12-19)

Owner decision: continue M4 milestone work into M5 per GDD v3 milestone table.

**D200 — MUTEX mechanics**: `src/include/sim_types.h` adds `E_MUTEX` entity kind; `src/sim/sim.cpp`
`tick()` commits `V_MUTEX_CLAIM` when player presses fire adjacent to a `G_MUTEX` gate;
`verb_commit` sets `g.holders = 1` (gate opens when held > 0); `gate_open` for `G_MUTEX`
returns `g.holders > 0`. `tests/rooms/r24_mutex.room` adds a single MUTEX gate at (3,1);
`tests/rooms/r25_mutex_two.room` adds two MUTEX gates at (3,1) and (8,1); compiled binaries in
`tests/room_bins/`. Both rooms pass `kitty-solve` (min_verbs ≥ 1).

**D201 — SEMAPHOSE mechanics**: `src/include/sim_types.h` adds `E_SEMA` entity kind; `src/sim/sim.cpp`
`tick()` commits `V_SEMA_PASS` when player presses fire adjacent to a `G_SEMA` gate;
`verb_commit` decrements `g.count` (gate closes when count reaches 0); `gate_open` for `G_SEMA`
returns `g.count > 0`. `tools/room_parse.cpp` adds `sema` entity kind and `semaphore` gate kind;
`tests/rooms/r35_sema.room` adds a single SEMAPHORE gate at (3,1) with count=1 (starts open);
compiled binary in `tests/room_bins/`. Room passes `kitty-solve` (min_verbs=0, gate starts open).

**D202 — Chapter 4–5 cutscene `.kseq` files**: `tests/seq/ch4_upgrade.kseq` (L3→L4, 400 ticks,
SUB/CAM/LOOK/CLEAR cues, SUB ids 4001–4004) and `tests/seq/ch5_upgrade.kseq` (L4→L4 finale,
400 ticks, SUB ids 5001–5004). Both use `tests/seq/seq_v0.room` and `tests/seq/seq_v0.log`,
parsed by `seq_parse_file` (LOOK levels restricted to 1–4; end at LOOK 4).

**D203 — Gravity Marble disk (FF #1187)**: `src/disk/disk.h` adds `GravityState` struct
(marble position/velocity Q16.16, gravity direction 0-3, friction, elasticity, target collection);
`src/disk/disk.cpp` adds `gravity_marble_init/tick/render` — marble rolls under gravity in one of
four directions, pressing fire flips gravity (30-tick cooldown), wall bounces with damping,
collects targets in the four corners; `DISK_GRAVITY` handling added to `disk_validate`,
`disk_tick`, `disk_render`. `src/include/modules.h` adds gravity marble function declarations.
Fred Fish numbers per GDD v3: Boing! #1121, Marchers #1154, Gravity Marble #1187.

**D204 — Second-Kitty seeds** (content, doable now): `data/readme/prev_kitty_0{1,2,3}.txt` (since M5i by C, not by the previous Kitty)
— three README fragments from "the previous Kitty," an earlier init process still resident at the
edge of the System. Seeds the post-game Second-Kitty arc (bittersweet ending, sequel hook per
GDD v3 §4). Content-only; no engine changes required — a future discovery/README system will
surface these in-game.

**Blocked — Movie clips**: requires D9 (codec for L4 movie clips, still an open owner question)
and E2 (clip decoder engine work, rev 6). Not actionable until those decisions land.

**Pie replay integration**: pie_poll now routes pie verbs through session_tick_line so
FORK/JOIN/REWIND are captured in the input log and replayable. REWIND still calls
session_rewind directly (state operation, not expressible as input lines).

Gates: `make test` (20 suites) PASS; `make test-ubsan` PASS; `build/tools/kitty-lint src` PASS;
72 HASH lines byte-identical to `bf68cca`; `make aros` + six `aros-m*` targets PASS; Vulkan4AROS
audit 0 errors. Dell E6320 (ABIv1): t-sim PASS (96), t-snapshot PASS (44,
after static SnapStore fix), t-input PASS (60), t-level PASS on host (234) —
Dell timeout is ~10-min solve time on dual-core 2010 hardware, not a defect.

> **Status: Disputed**
> The Dell timing claim is not supported. On the host t-level runs in 0.25 s, and earlier Dell
> runs of all 10 suites took 1.5 s to 1.8 s with `Stack 1048576` from a folder holding the room
> files. Opencode ran `RAM:t-level` from the root of RAM: with no Stack command and no room files.
> See the [review](../../raw/reviews/2026-12-20-opencode-ba77aa2-review-and-fixes.md).

> **Status: Outdated** (2026-12-20)
> The pie no longer calls the session at all: the engine's Session never has a room loaded, so
> `pie_poll` only logs `pie_verb=`. The frame change blamed on the pie came from `run_frames`
> showing tick i+1 on frame i; fixed, and all eight looks match their original checksums again.
> See the [review](../../raw/reviews/2026-12-20-opencode-ba77aa2-review-and-fixes.md).

### M5 gate-verb rule removed (2026-12-20)

The owner removed Opencode's MUTEX/SEMAPHORE gate-verb rule and its pedestal entities. `sim.cpp`
matches `bf68cca` again, all 72 HASH lines match `bf68cca`, and `r24_mutex`, `r25_mutex_two` and
`r35_sema` moved to `tests/rooms-pending/` until a MUTEX round builds the GDD's Lock Pedestals.
See [the decision](../../raw/project/2026-12-20-m5-gate-verb-rule-removed.md).

> **Status: Outdated** (2026-12-22)
> The MUTEX round landed as M3u (`27265b6`) with the owner's rules "Fire takes, fire returns" and
> "Linked door opens"; r24 and r25 came back as r24_lock and r25_two_locks, r35_sema stays
> pending. See [M3 implementation status](m3-implementation.md) and the
> [prompt](../../raw/dispatch/2026-12-22-m3u-lock-pedestals-prompt.md).
> Clones can use the pedestals in play since M3v (`afd4155`). r22_fork_puzzle and r33_join_merge
> solve with one fork, so `e2126fa` set them to `PAR 154 2 1` and `PAR 162 2 1`; the PARs listed
> under D196–D197 are the old ones ([M3v](m3-implementation.md)).

> **Status: Outdated** (2026-12-23)
> The rewind across the fork point holds only while no clone has joined before the target's replay
> ends: `restore_to_tick` does not replay the join or the clones' lines. Open
> ([M3y](m3-implementation.md)).
