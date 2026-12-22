# M3u dispatch prompt: MUTEX Lock Pedestals

> Source: Docs/Development/dispatch/m3u_lock_pedestals_opencode_prompt.md (gitignored; this is the committed copy), dispatched in the Claude Code session
> Collected: 2026-12-22
> Published: 2026-12-22

On 2026-12-22 the owner asked to "dispatch the next most logical task to Opencode, same rules".
With M3's list built, the next item was the MUTEX Lock Pedestals round that the 2026-12-20
decision had parked r24_mutex, r25_mutex_two and r35_sema for. GDD v3 leaves two rules open, and
the owner chose them that day: "Fire takes, fire returns" (stand on a free pedestal and press
fire to take its lock, press fire on it again to put it back; a clone pressing fire on a held
pedestal waits there until it is free) and "Linked door opens" (each pedestal is linked to a
MUTEX door that is passable while its lock is held).

Claude's own choices where the GDD is silent: Kitty never waits (fire on a lock a clone holds
does nothing); a clone that finishes or dies keeps its locks, so the room needs Retry (the GDD's
zombie rule); the lowest clone slot wins a freed lock. Every new rule runs only when
`WF_LOCKS` is set, which the loader sets only for a room with a pedestal, so every existing
room, replay and hash must stay byte-identical (a stop gate). The pedestal lives in the gate's
`RoomGateBin` pad fields and in `w.pad[2 + g]`, so neither `World` (10296 B) nor `RoomBin`
(4036 B) changes size. Deltas D220-D226: the representation, the grammar and loader
(`GATE m1 mutex pos=… pedestal=x,y`), the lock rules in `tick()`, `lock_waits` and
`lock_deadlock`, the solver's `M_TAP` macro, t-sim cases with a two-clone deadlock, and the
rebuilt rooms r24_lock and r25_two_locks. Out of scope: drawing pedestals and wait arrows, a
solver-proven deadlock room with clones, r35_sema.

Launch: tools/h2/h2_dispatch_launch.sh with --out build/m3u-run, model
nvidia/qwen/qwen4-35b-a3b, ref 6f2c9a980d13dbcf06ebe995eb74a07b36373ece, harvest build/m3u. The
first launch failed before Opencode ran: the launcher change `61abe62` copied the
aros-architecture skill into the Harness2 tree without naming it in the always-on text, and
h2run refused the tree. Claude added a trigger line to `tools/h2/h2tree/guardrails.md`
(committed as `0682d35`) and relaunched.

Baselines measured before the dispatch at `6f2c9a9` (tree `109f6975`): `make test` rc 0 with 22
suites; 81 HASH lines; 44 replay checksums OK; `tests/rooms/check.sh`: 19 rooms,
`CENSUS rooms pass=63 fails=0 blocked=0`, `ROOMS PASS`; the 19 rooms compiled without `--id`
recorded as sha256 for the byte-identity gate.

The prompt as dispatched:

# opencode prompt — Kitty: Core Awakening, **M3u** (host only: MUTEX Lock Pedestals in the sim — take and return a lock with fire, a linked door, waiting clones and deadlock detection; two rooms rebuilt) (2026-12-22)

## Owner authorization (read first — opencode never edits this block)

    PHASE: M3u (host only). GDD v3 §5.1, MUTEX row: "Lock Pedestals hold one token. A bridge or
           door is solid only while its lock is held. Two-lock rooms teach ordering: clones that
           take locks in opposite order deadlock visibly". §5.2: "Most verbs are places
           (pads, pedestals, gates …). Walking onto them and pressing fire is the whole
           interaction." On 2026-12-20 the owner removed a fire-next-to-the-gate MUTEX rule and
           parked r24_mutex, r25_mutex_two and r35_sema in tests/rooms-pending/ "until a MUTEX
           round builds the GDD's Lock Pedestals: cells to stand on, claim and release through
           the input log, and a two-lock deadlock room". On 2026-12-22 the owner chose the rules:
           **fire takes, fire returns** (stand on a free pedestal and press fire: the thread
           holds its lock; press fire on it again to put it back; a clone pressing fire on a
           held pedestal waits there until it is free), and **a held lock opens its linked
           door**. M3u builds exactly that in src/sim/, the room grammar and the solver, rebuilds
           r24 and r25 as pedestal rooms, and proves the deadlock in t-sim. Every existing room,
           replay and hash stays byte-identical.
    BOOTS GRANTED: 0
    LANE: none. Nothing in this round starts an AROS guest, writes to ~/Work/lanes/, or talks to a
           spike server.
    GPU: host lavapipe only, always selected with
           VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.json on every command that creates a
           Vulkan instance. Never run anything on the NVIDIA or the AMD (RADV) driver; never
           unset or widen VK_DRIVER_FILES. If lavapipe can't run in the sandbox, S-frames is
           BLOCKED (never PASS) and the rest of the round goes on.
    WRITE: ~/Work/Kitty/ — the repo at HEAD 6f2c9a9 (tree hash pinned in script 0), only:
           src/include/sim_types.h and src/sim/sim.cpp (D220–D223); src/level/level.cpp (D221);
           tools/room_parse.cpp (D221); tools/solve.cpp (D224); tests/t-sim.cpp (D225, additive:
           new cases after the existing ones); tests/rooms/r24_lock.room and
           tests/rooms/r25_two_locks.room (new, D226; tests/rooms/ holds only `.room` files, as
           r43_forkjoin does); tests/rooms/check.sh
           only if a new negative case needs a line (additive); tests/rooms-pending/README.md
           (one line saying r24 and r25 are rebuilt as r24_lock and r25_two_locks; r35_sema
           stays). Every other file this round writes goes under build/m3u/.
    DO NOT EDIT: everything else, in particular src/session/, src/snapshot/, src/input/,
           src/render/, src/app/, shaders/, data/, every existing room, compiled room and replay
           (tests/rooms/r01…r43*, tests/replays/, tests/rooms-pending/ other than its README
           line), every existing test other than the additive t-sim cases,
           tools/kitty-lint.rules, ~/Work/Kitty/Docs/, ~/Work/Kitty/llm-wiki/, README.md,
           LICENSE, every existing build/<round>/ directory.
    BUILDS: host g++ through the repo Makefile. The AROS cross-build only through the Makefile, with
           the toolchain from the environment (`. Docs/Development/aros-env.sh`); compile and link
           only, never run on a guest.
    RUN: the repo's binaries, tests and tools; build/linux/kitty only with --headless and the
           lavapipe VK_DRIVER_FILES above; the gates below exactly as specified; read-only shell
           commands; small analysis scripts you write under build/m3u/ (Python 3 standard library
           only, run with `python3 -I -B`); the Vulkan4AROS audit script (S-v4a) exactly as
           specified.
    VULKAN4AROS REPO, ~/Work/aros-up/, ~/Work/Opencode/, ~/.claude/, ~/.agents/: READ-ONLY.
    GIT: read-only (status, log, show, diff, rev-parse, ls-files, archive into build/m3u/). No
           commit, reset, checkout, restore, switch, branch, stash, tag, merge, rebase, push, or
           anything that moves HEAD, the index or a ref, for any reason. The owner commits after
           review.
    PACKAGES: install nothing. WEB: read-only research allowed; post nothing, download no binaries.

Don't ask for, infer, widen or grant any authorization yourself. If the work seems to need
something outside this block, stop that item, mark it FAIL or BLOCKED, and list it in the report.

## Time budget (read this first)

Harness2 stops the run at 3 hours. This round is larger than M3s/M3t; keep to the order:

- **No baseline build.** The baselines are files, measured by Claude at `6f2c9a9`:
  `Docs/Development/dispatch/m3u_base/hash_lines.txt` (the 81 sorted HASH lines of every suite
  that prints them), `Docs/Development/dispatch/m3u_base/replays.sha256` (checked from inside
  `tests/replays/`) and `Docs/Development/dispatch/m3u_base/rooms.out` (the full
  `tests/rooms/check.sh` output) and `m3u_base/rooms_bin.sha256` (the 19 existing rooms compiled
  by `kitty-cc` without `--id`). Don't build `build/m3u/base/`.
- **Reading: at most 20 minutes before the first edit**, and only what the design deltas touch.
- In W0, write `build/m3u/report.md` as a skeleton with all seven section headings; fill each
  section the moment its material exists.
- Write each gate's census line into `build/m3u/census.txt` as soon as the gate finishes. When a
  gate is re-run, **replace** its line; never leave an old FAIL next to a new PASS.
- Compare HASH lines and file hashes only, never make's `Entering directory` lines or paths.
- **Plants run only in a copy** (`build/m3u/plant/<name>/`), never in the live tree.
- **Every engine run sets its settings explicitly**: start each command with
  `env -u KITTY_FOG -u KITTY_POINTLIGHTS -u KITTY_RESOLUTION`.
- Write no backup or scratch file outside `build/m3u/`. Edit the Makefile not at all.
- Order: S0.pin; D220–D223 and D225, then S-host, S-sim, S-hash (the stop gate: run it before
  anything else once t-sim passes); D221's grammar, D224, D226, then S-cc, S-rooms; S-ubsan,
  S-lint, S-replays, S-frames; plants (a) and (b) first, (c) and (d) if time is left; S-clean,
  S-aros, S-v4a; census and report.

## Required reading and tools (list each in report section 7)

1. **Skills.** Read and follow every relevant skill in `~/.claude/skills/` and
   `~/.agents/skills/`, at least: `karpathy-guidelines`, `karpathy-llm-wiki` (how to query the
   wikis), `aros-development` (S-aros), `aros-audit` (S-v4a) and `aros-architecture` (its
   guardrails; run its archguard on your diff if the skill says to, and report the result). If
   your client loads skills itself, use it; otherwise read the SKILL.md files.
2. **The Kitty llm-wiki** (`llm-wiki/` in the repo, read-only): start at `wiki/index.md`; read
   `wiki/process/m4-implementation.md` (M4a's forkjoin gate, D130, and "M5 gate-verb rule
   removed"), `raw/project/2026-12-20-m5-gate-verb-rule-removed.md`,
   `wiki/process/opencode-dispatch-lessons.md`, and GDD v3
   `raw/game-design/2026-10-31-gdd-v3.md` §5.1–§5.3.
3. **The Vulkan4AROS llm-wiki** (`~/Work/projects/Vulkan4Aros/llm-wiki/`, read-only): start at
   `index.md`; consult it for the AROS build facts S-aros relies on. Report what you used with
   file and line, or say it records nothing relevant.
4. **The code you build on**: `src/include/sim_types.h` (World, PadRec, CloneRec, GateRec,
   RoomGateBin, the WF_* flags, the static_asserts), `src/sim/sim.cpp` (`move_actor`,
   `clone_step`, `tick` steps 1–6, `verb_commit` V_MUTEX_CLAIM, `sim_clone_spawn`,
   `sim_clone_feed`), `src/level/level.cpp` (`lv_world_from_room`), `tools/room_parse.cpp` (the
   GATE line), `tools/solve.cpp` (macros, `apply_macro`, `legal_macros`, `state_key`),
   `tests/t-sim.cpp` (its clone cases), `tests/rooms/check.sh`, `tests/rooms/r09_mutex.room`,
   `tests/rooms/r43_forkjoin.room` and how r43's files were added in M4a.
5. **Internet research only where the wikis and sources fall short.** Cite each fact you rely on.
6. **The Vulkan4AROS audit script** (gate S-v4a below).

## What this task is

- Pedestals in the World without changing its size or any existing room's bytes (D220, D221).
- The lock rules in `tick()`: fire takes, fire returns, waiting clones, the linked door (D222).
- Deadlock detection as a pure query (D223).
- The solver learns the pedestal tap (D224).
- t-sim cases, including a two-clone deadlock (D225).
- Two rebuilt rooms, r24_lock and r25_two_locks (D226).

Out of scope (say so in the report, nothing more): drawing the pedestals and the wait arrows (a
renderer round), a solver-proven two-lock deadlock room with clones, and the semaphore room r35.

## Verified facts (measured 2026-12-22 — don't re-derive, don't contradict)

| Fact | Measured |
|---|---|
| Repo | `~/Work/Kitty`, `main` at `6f2c9a9` (tree `109f6975`), clean. |
| Host gates at HEAD | `make shaders linux tools` rc 0; `make test` rc 0, 22 suites; 81 HASH lines (`m3u_base/hash_lines.txt`), among them `HASH level.replay.r09_mutex 0080ac6bc2eef647` and `HASH level.replay.r12_mixed 4cdf0070ee87f134`; `sha256sum -c m3u_base/replays.sha256` inside `tests/replays/`: 44 OK. |
| Rooms at HEAD | `tests/rooms/check.sh` (after `make tools`): 19 rooms, `CENSUS rooms pass=63 fails=0 blocked=0`, `ROOMS PASS` (`m3u_base/rooms.out`). It takes about 20 minutes here (the forkjoin rooms solve through the session), so run it in the background and once only after the rooms are final. |
| Sizes | `World` is 10296 B and `RoomBin` 4036 B (static_asserts); `RoomGateBin` is `u16 kind, x, y, n, pad0, pad1, pad2, pad3` and every existing compiled room has its pad fields 0; `PadRec` is `u32 x, y, kind, state`; `lv_world_from_room` fills only `pad[0]` (goal) and `pad[1]` (spawn); `WorldHeader.flags` uses bits 0 (`WF_FORK_RECORDING`) and 1 (`WF_REWIND_PENDING`) and nothing assigns it wholesale; `CloneRec.flags` is set to 0 by `sim_clone_spawn` and read nowhere. |
| Fire | `tick()` step 1 increments `w.hold[0]` while fire is held and zeroes it otherwise, so `fire && w.hold[0] == 1` is the press tick. A clone's input line arrives through `sim_clone_feed` into `pad1` (dir in bits 0–7, fire in bits 8–15) and is consumed in `clone_step`; a frozen clone consumes nothing and its cursor does not advance. |
| Headless frames at HEAD | `build/linux/kitty --headless --frames 300 --dump 0,30,150,299 --out DIR [--look build/look/l2.lookbin]`, rc 0, `validation_messages=0`: default `878c26097f01fc0c 107a3610eb71819a 43998564db836431 1934b465645ac710`; l2 `f2108fdf2f6d3ee0 b471796a113d7599 8608a5863ea0ab71 5ed26c61c9326524`. |
| AROS build | `. Docs/Development/aros-env.sh`; `make aros` rc 0; `make aros-m2 aros-m3a aros-m4a aros-m3d aros-m3e aros-m3f` → six `PASS` lines, every `aros-gates:` line `und=0 r12=0`. |
| Vulkan4AROS audit | `bash ~/Work/projects/Vulkan4Aros/scripts/aros_audit.sh` (its tree moves; any commit): rc 0, `Audit complete: 0 error(s), 0 warning(s)` on 2026-12-22. Run it by full path. If it can't run, the gate is BLOCKED. |

## Design deltas (D220–D226 are new — implement exactly; list them in the report)

**D220 — the World representation (no size change).** In `sim_types.h`:

- `PadKind` gains `K_PEDESTAL` **appended** (value 4; existing values unchanged).
- `constexpr u32 WF_LOCKS = 1u << 2;` — set on a World only when its room has at least one
  pedestal. **Every new rule in D222 runs only when `w.head.flags & WF_LOCKS`**; in any other
  World no new byte is ever written, so every existing hash stays identical.
- The pedestal linked to gate `g` lives in `w.pad[2 + g]` (g = 0..7, so slots 2..9):
  `x, y` its cell, `kind = K_PEDESTAL`, `state` = the holder: `0` free, `1` Kitty,
  `2 + c` clone slot `c`.
- `CloneRec.flags`: bit 0 = the clone's fire bit on the last line it consumed; bit 1 = it
  pressed fire this tick (set in `clone_step`, consumed and cleared by the lock step); bits
  8..15 = the gate index + 1 of the pedestal it is waiting on (0 = not waiting).
- Add `const char* lock_holder_name(u32 state)` only if you need it for logs; nothing else
  changes in the header except the D223 declarations.

**D221 — the room grammar and loader.** A MUTEX gate may name its pedestal:
`GATE m1 mutex pos=9,1 pedestal=7,1`.

- `room_parse.cpp`: `pedestal=x,y` is accepted only on a `mutex` gate (else the Guru line
  `pedestal= only on a mutex gate`); the cell must be in bounds (`pedestal out of bounds`), on
  floor (`pedestal not on floor`), and not on any gate, requester, window, the spawn or the
  goal, nor on another pedestal (`pedestal cell taken`). It is stored in the gate's
  `RoomGateBin`: `pad0 = x`, `pad1 = y`, `pad2 = 1`. Rooms without `pedestal=` compile
  byte-identically to today.
- `lv_world_from_room`: for gate `i` with `kind == G_MUTEX && pad2 == 1`, set
  `w.pad[2 + i] = { pad0, pad1, K_PEDESTAL, 0 }` and `w.head.flags |= WF_LOCKS`.

**D222 — the lock rules in `tick()`** (all inside `if (w.head.flags & WF_LOCKS)`):

1. **A linked door:** a `G_MUTEX` gate `g` whose `w.pad[2 + g].kind == K_PEDESTAL` is *linked*.
   Its `holders` is set to `1` when its pedestal's state is non-zero and `0` otherwise; set it
   right after the lock step below, and once in `lv_world_from_room` (0). `gate_open` is
   unchanged (`holders > 0`). `verb_commit(V_MUTEX_CLAIM, g)` on a linked gate returns
   `E_SCHEMA` (unlinked gates, like r09's, keep the old verb exactly).
2. **Waiting clones consume nothing:** in `clone_step`, an active clone with a non-zero wait
   (bits 8..15) is skipped like a frozen one (its line stays, its cursor does not advance), and
   only then is the wait checked again in the lock step. A clone that consumes a line sets
   `flags` bit 1 when that line's fire bit is set and bit 0 is clear (a press), then stores the
   line's fire bit in bit 0.
3. **The lock step** — a new step between step 4 (entities, after the patrol death check) and
   step 5. In this fixed order:
   - **Kitty:** if `w.player.fire && w.hold[0] == 1` and Kitty's cell is pedestal `p`'s cell:
     free → `state = 1`; held by Kitty → `state = 0`; held by a clone → nothing (Kitty never
     waits).
   - **Clones, slot 0..15:** for a clone with `flags` bit 1 set (clear the bit here), standing
     on pedestal `p`:
     free → `state = 2 + c`; held by itself → `state = 0`; held by anyone else → the clone
     waits: `flags |= (g + 1) << 8`.
   - **Waiters, slot 0..15:** a waiting clone whose pedestal is now free takes it
     (`state = 2 + c`) and clears its wait, in slot order (the lowest slot wins a freed lock).
   - Then the linked doors (rule 1).
4. **Held locks stay held** when their holder finishes its recording, dies or idles as a zombie
   (GDD §5.3's zombie rule: the room then needs Retry). Rewind and Retry restore the whole World,
   pedestals included; nothing new is needed for them.
5. Order inside a tick must be exactly as above; write it as a small static function
   `lock_step(World&)` called from `tick()`, with a comment naming D222.

**D223 — deadlock as a pure query.** In `sim.cpp`, declared in `sim_types.h`:

```cpp
struct LockWait { u32 waiter; u32 gate; u32 holder; };   // waiter/holder: 1 Kitty, 2+c clone c
u32 lock_waits(const World& w, LockWait* out, u32 cap);   // every waiting clone, slot order
bool lock_deadlock(const World& w);                       // a cycle in the wait-for graph
```

`lock_deadlock` follows each waiting clone to its pedestal's holder; if that holder is a clone
that is itself waiting, it continues; a return to the starting clone within 16 steps is a
deadlock. Both are read-only (a renderer round will draw the wait arrows from `lock_waits`).

**D224 — the solver.** In `tools/solve.cpp`:

- A new macro `M_TAP = 7`: one tick with `dir = 0, fire = 1` (cost 1 tick, counted as 1 verb).
  `legal_macros` offers it only when `w.head.flags & WF_LOCKS` and Kitty stands on a pedestal
  cell whose state is 0 or 1 (taking or returning makes sense; a clone's lock does not). It
  works in both the plain and the session (forkjoin) paths, like `M_WAIT`.
- `state_key` hashes the ten pad states `w.pad[0..9].state` **only when** `WF_LOCKS` is set, so
  every existing room's key, search and result stay identical.
- The `M_VERB V_MUTEX_CLAIM` offer skips linked gates.

**D225 — t-sim cases** (appended after the existing cases; the existing output lines unchanged).
Build the Worlds in code (a small grid, one linked mutex gate or two, `WF_LOCKS` set as the
loader would) and print new HASH lines `HASH sim.lock_toggle`, `HASH sim.lock_wait`,
`HASH sim.lock_deadlock` (FNV of the final World). Check:

- Kitty presses fire on a free pedestal → `state == 1`, its door open; a second press → free,
  door closed; holding fire for 30 ticks counts as one press; a jump tap elsewhere changes
  nothing.
- Kitty presses fire on a pedestal held by a clone → nothing changes.
- A clone takes a free pedestal; a second clone pressing fire there waits, its cursor frozen for
  every tick of the wait; when the first returns the lock, the waiter takes it that same tick and
  resumes consuming lines the next tick.
- Two clones, two pedestals A and B: clone 0 takes A then walks to B and presses fire; clone 1
  takes B then walks to A and presses fire → both wait, `lock_deadlock` true, `lock_waits`
  returns 2 edges `{2,gB,3}` and `{3,gA,2}` (gate indices as built); 100 more ticks change
  neither clone's cursor.
- A clone holding a lock whose recording ends keeps it (zombie); one that dies on a patrol
  keeps it too.
- `verb_commit(V_MUTEX_CLAIM)` on a linked gate → `E_SCHEMA`; on an unlinked gate still `OK`.
- A World without `WF_LOCKS` but with a pedestal-like pad: none of the rules run (state never
  changes).

**D226 — two rebuilt rooms** (in `tests/rooms/`, through the existing pipeline as r43 was):

- `r24_lock` (ch4): one corridor; a pedestal before a linked MUTEX door; the goal behind it.
  Kitty walks onto the pedestal, presses fire, walks through, wins.
- `r25_two_locks` (ch4): two linked doors in series, each with its own pedestal before it, so
  Kitty takes both locks (she may hold two) and reaches the goal.
- PAR, PAR verbs and PAR clones as the room checks demand (the solver's result; the cheese check
  must not fire). Both must be solved by `kitty-solve`, replay through `kitty-hash` to the
  solver's hash, and pass every per-room gate in `check.sh`. Delete nothing in
  `tests/rooms-pending/`; add its README line.

## Work items

1. **W0** — script 0 (`build/m3u/s0.sh`): record HEAD and tree, check both equal the pins and that
   `git status --porcelain` is empty. Write the report skeleton.
2. **W1** — the reading (at most 20 minutes); fill report section 7.
3. **W2** — D220, D222, D223, D225; S-host, S-sim, **S-hash**.
4. **W3** — D221, D224, D226; S-cc, S-rooms.
5. **W4** — the remaining gates, plants (in copies), S-clean, S-aros, S-v4a, the census, the
   report.

## Known-bad plants (each in its own copy under `build/m3u/plant/<name>/`, never in the live tree)

(a) a waiting clone still consumes its line → t-sim FAILs (the frozen-cursor check);
(b) a second press on Kitty's own lock does not return it → t-sim FAILs; (c) the linked door's
`holders` is never updated → S-rooms FAILs (r24_lock unsolvable); (d) the lock step runs without
the `WF_LOCKS` guard and writes clone `flags` bit 0 in every World → S-hash FAILs or, if no
existing replay presses fire with a clone, report that it was UNCAUGHT and why. S-canfail needs
(a) and (b); (c) and (d) count when run.

## Acceptance gates (each output in `build/m3u/logs/<name>.out`)

| Gate | Command | PASS when |
|---|---|---|
| S0.pin | script 0 | HEAD `6f2c9a9`, tree `109f6975…` recorded; tree clean at start (stops the round on FAIL) |
| S-host | `make test` | rc 0, every suite rc 0 (22 suites) |
| S-sim | `build/tests/t-sim`, run twice | rc 0, `fails=0`, the D225 checks among them, both runs byte-identical |
| S-hash | the sorted HASH lines of every suite, without the three new `sim.lock_*` lines | equal to `m3u_base/hash_lines.txt` (81 lines) — **a stop gate** |
| S-replays | `make replays` | rc 0; `git status --porcelain tests/replays` empty; `sha256sum -c m3u_base/replays.sha256` inside `tests/replays/`: 44 OK |
| S-cc | `kitty-cc` on four bad copies of r24_lock under build/m3u/ (pedestal on a semaphore gate, off floor, on the gate's own cell, out of bounds) | each rc non-zero with its D221 Guru line; `build/tools/kitty-cc tests/rooms/<r>.room OUT/<r>.bin` (no `--id`) for each of the 19 existing rooms, then `sha256sum -c m3u_base/rooms_bin.sha256` inside OUT: 19 OK |
| S-rooms | `tests/rooms/check.sh` (needs `make tools`) | `fails=0 blocked=0`, `ROOMS PASS`, every line of `m3u_base/rooms.out` still present and PASS, plus PASS lines for r24_lock and r25_two_locks |
| S-ubsan | `make test-ubsan` | rc 0 |
| S-lint | `build/tools/kitty-lint src` | rc 0 |
| S-frames | `make shaders linux` and the lookbins; headless frames default and `--look build/look/l2.lookbin` | prefixes equal the fact exactly, `validation_messages=0` |
| S-canfail | plants (a) and (b) required, (c) and (d) when run | each FAILs its gate (or (d) reported UNCAUGHT with the reason) |
| S-clean | `git diff --stat` and `git status --porcelain` before and after the plants | identical, and no plant edit in the live tree |
| S-aros | `. Docs/Development/aros-env.sh && make aros aros-m2 aros-m3a aros-m4a aros-m3d aros-m3e aros-m3f` | `make aros` rc 0; six `PASS` lines; every `aros-gates:` line `und=0 r12=0` |
| S-v4a | `bash ~/Work/projects/Vulkan4Aros/scripts/aros_audit.sh` (read-only; temp files only under /tmp) | runs to its summary line with 0 errors; if it can't run: BLOCKED with the reason, never PASS |

`build/m3u/census.txt` lists one line per gate (the latest run only) and ends
`CENSUS chain ok gates=<n> pass=<n> fails=<n> blocked=<n>`.

## Report (`build/m3u/report.md`)

1. The census, copied from `census.txt`.
2. FAIL and BLOCKED gate lines, copied, nothing appended.
3. D220–D226 as implemented, one line each with file paths; line counts per file; the three
   `HASH sim.lock_*` lines; the two rooms' text and their solver lines (ticks, verbs, clones).
4. Each plant: what it changes, the gate it breaks, the FAIL line.
5. Files changed, from `git status --porcelain`, and the full `git diff --stat`.
6. Departures from this prompt: each one, or "none".
7. Reading and research (at most 40 lines): each skill read, each wiki article read (both wikis),
   each design source, web page or file relied on, with the fact it gave.

## Stop conditions

Stop the round and report when: script 0 fails; any step would need something outside the
authorization block; S-hash shows any change to the 81 baseline lines and you can't find the
cause in your own change within 20 minutes; an existing room's compiled bytes change; or a test
exposes a defect in existing `src/` or `tools/` outside D220–D224: keep the test, mark FAIL,
report the line; don't fix it.
