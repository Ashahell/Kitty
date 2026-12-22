# M3w dispatch prompt: the engine plays a room

> Source: Docs/Development/dispatch/m3w_engine_room_opencode_prompt.md (gitignored; this is the committed copy), dispatched in the Vulkan4AROS Claude Code session
> Collected: 2026-12-22
> Published: 2026-12-22

On 2026-12-22 the owner asked to "dispatch the next most logical Kitty task to OpenCode". M3v had
run and been reviewed but was not landed: its patch (`build/m3v-run/m3v_final.patch`) and the r22
and r33 PAR change wait for the owner in the Kitty session. So this round had to stay clear of
M3v's files. It takes the gap several records name: the engine never loads a room.

Claude tried the design in a throw-away prototype first. All 19 rooms with a corpus log replayed
in the engine to their exact corpus hash, `make test` 22 suites rc 0, the default and l2 frames
unchanged. Found on the way:

1. **Stack:** on AROS `run_engine` needs 523,872 bytes of stack, `Session` alone 234,248, while
   the engine's startup check accepts 262,144. The `Session` local came in with `34332fe`
   (2026-12-20). The round moves this state off the stack; the prototype needs 6,000 bytes.
2. **The hub screen draws nothing.** `render_frame`'s hub path calls neither `r_draw` nor
   `r_overlay`, and `r_append_ui` needs the first and its quads the second. Read from the code;
   the same omission gave black room frames in the prototype. Not in this round.
3. **Six rooms cannot be won from live input:** r03, r06, r09, r10, r11 and r12 need JUMP, FORBID,
   a plain mutex claim or a requester button, and nothing in the session commits those from the
   keys. The 13 others win without their logged verbs. Which gesture commits them is the owner's
   call.

Claude's choices: flat greybox shapes, not the isometric art; Space as the fire key; the round is
host only, so the windowed run stays untested. Deltas D232-D236.

Launch: tools/h2/h2_dispatch_launch.sh with --out build/m3w-run, model
nvidia/qwen/qwen4-35b-a3b, ref a5e868f8e8e920ded1f05cf1fac507cea9d4a5fb, harvest build/m3w. The
prompt follows as dispatched.

---

# opencode prompt — Kitty: Core Awakening, **M3w** (host only: the engine plays a room — `--room FILE` loads a room into the Session, draws it as flat greybox shapes, takes the arrow keys and Space, and replays a recorded log to the exact corpus hash) (2026-12-22)

## Owner authorization (read first — opencode never edits this block)

    PHASE: M3w (host only). Every rule of the game runs in tests and tools, but the engine has
           never loaded a room: `session_load_room` is never called in src/app/main.cpp, so
           nobody can see or play one. This round adds that, as plain flat shapes ("greybox").
           It also takes the engine's large state off the stack, which AROS cannot hold.
    BOOTS GRANTED: 0
    LANE: none. Nothing in this round starts an AROS guest, writes to ~/Work/lanes/, or talks to a
           spike server.
    GPU: host lavapipe only, always selected with
           VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.json on every command that creates a
           Vulkan instance. Never run anything on the NVIDIA or the AMD (RADV) driver; never
           unset or widen VK_DRIVER_FILES. If lavapipe can't run in the sandbox, the gates that
           need it are BLOCKED (never PASS) and the rest of the round goes on.
    WRITE: ~/Work/Kitty/ — the repo at HEAD a5e868f (tree hash pinned in script 0), only:
           src/roomview/roomview.h and src/roomview/roomview.cpp (new, D233, D234);
           tests/t-roomview.cpp (new, D236); src/app/main.cpp (D232, D235);
           src/include/platform.h, src/platform/linux/plat.cpp and src/platform/aros/plat.cpp
           (only the one key of D234); Makefile (additive: the new module, its include path and
           its test). Every other file this round writes goes under build/m3w/.
    DO NOT EDIT: everything else, in particular src/session/, tools/ and tests/t-session.cpp and
           tests/rooms/ and tests/replays/ (another round, M3v, has unlanded changes there),
           src/sim/, src/snapshot/, src/input/, src/level/, src/render/, src/hub/, src/ui/,
           src/window/, shaders/, data/, every existing test, ~/Work/Kitty/Docs/,
           ~/Work/Kitty/llm-wiki/, README.md, LICENSE, every existing build/<round>/ directory.
    BUILDS: host g++ through the repo Makefile. The AROS cross-build only through the Makefile, with
           the toolchain from the environment (`. Docs/Development/aros-env.sh`); compile and link
           only, never run on a guest.
    RUN: the repo's binaries, tests and tools; build/linux/kitty and build/linux-debug/kitty only
           with --headless and the lavapipe VK_DRIVER_FILES above; the gates below exactly as
           specified; read-only shell commands; small analysis scripts you write under build/m3w/
           (Python 3 standard library only, run with `python3 -I -B`); the Vulkan4AROS audit
           script (S-v4a) exactly as specified.
    VULKAN4AROS REPO, ~/Work/aros-up/, ~/Work/Opencode/, ~/.claude/, ~/.agents/: READ-ONLY.
    GIT: read-only (status, log, show, diff, rev-parse, ls-files, archive into build/m3w/). No
           commit, reset, checkout, restore, switch, branch, stash, tag, merge, rebase, push, or
           anything that moves HEAD, the index or a ref, for any reason. The owner commits after
           review.
    PACKAGES: install nothing. WEB: read-only research allowed; post nothing, download no binaries.

Don't ask for, infer, widen or grant any authorization yourself. If the work seems to need
something outside this block, stop that item, mark it FAIL or BLOCKED, and list it in the report.

## Time budget (read this first)

Harness2 stops the run at 3 hours. The last two rounds ran out of time with most gates unrun, so:

- **No baseline build.** The baselines are files in `Docs/Development/dispatch/m3w_base/`:
  `hash_lines.txt` (84 sorted HASH lines) and `replays.sha256` (44 files, checked from inside
  `tests/replays/`).
- **Reading: at most 20 minutes before the first edit.** The change is about 400 lines.
- In W0, write `build/m3w/report.md` as a skeleton with all seven section headings; fill each
  section the moment its material exists.
- Write each gate's census line into `build/m3w/census.txt` as soon as the gate finishes. When a
  gate is re-run, **replace** its line.
- Run slow, independent gates side by side in the background (at most 4 at a time).
- **Plants run only in a copy** (`build/m3w/plant/<name>/`), never in the live tree.
- **Every engine run sets its settings explicitly**: start each command with
  `env -u KITTY_FOG -u KITTY_POINTLIGHTS -u KITTY_RESOLUTION`.
- Comments in `src/` must not contain the word "new" or "delete" followed by a space: lint rule L7
  matches them even in a comment. L5 refuses `static Type name;` in `src/`: use an array or a
  brace initialiser. Run `build/tools/kitty-lint src` after your first edit.
- End every file you write with a newline.

## Required reading and tools (list each in report section 7)

1. **Skills.** Read and follow every relevant skill in `~/.claude/skills/` and
   `~/.agents/skills/`, at least: `karpathy-guidelines`, `karpathy-llm-wiki` (how to query the
   wikis), `aros-development` (S-aros), `aros-audit` (S-v4a) and `aros-architecture` (its
   guardrails; run its archguard on your diff and its aros_lint on `build/aros/kitty`, and report
   both results).
2. **The Kitty llm-wiki** (`llm-wiki/` in the repo, read-only): start at `wiki/index.md`; read the
   M3u and M3v sections of `wiki/process/m3-implementation.md`, the "Hub v0" and pie parts of
   `wiki/process/m4-implementation.md`, `wiki/process/opencode-dispatch-lessons.md`, and GDD v3
   `raw/game-design/2026-10-31-gdd-v3.md` §5.1–§5.3.
3. **The Vulkan4AROS llm-wiki** (`~/Work/projects/Vulkan4Aros/llm-wiki/`, read-only): start at
   `index.md`; consult it for the AROS build facts S-aros relies on. Report what you used with
   file and line, or say it records nothing relevant.
4. **The code you build on**: all of `src/app/main.cpp`; `src/session/session.h` and
   `session.cpp`; `in_poll` in `src/input/input.cpp`; `r_begin`, `r_draw`, `r_append_ui` and
   `r_overlay` in `src/render/render_frame.cpp`; `hub_frame` in `src/hub/hub.cpp`;
   `src/ui/menu.h`; `gate_open` in `src/include/flowfield.h`; the World structs, `lock_waits` and
   `lock_deadlock` in `src/include/sim_types.h`; `tools/room_parse.h`; the `--session` part of
   `tools/kitty-hash.cpp`.
5. **Internet research only where the wikis and sources fall short.** Cite each fact you rely on.
6. **The Vulkan4AROS audit script** (gate S-v4a below).

Out of scope (say so in the report, nothing more): isometric room art, animation between cells,
sound, text on the room screen; a live key for the verbs that have none (see the facts); the hub
screen, which draws nothing today (see the facts); the pie menu; drawing a room's `PANE` objects
(no room in `tests/rooms/` has one); moving from one room to the next.

## Verified facts (measured by Claude 2026-12-22, partly on a throw-away prototype of this design)

| Fact | Measured |
|---|---|
| Repo | `~/Work/Kitty`, `main` at `a5e868f` (tree `2401e2e7`), clean. Outside `llm-wiki/` it is identical to `f13c030`. |
| Host gates at HEAD | `make shaders linux tools` rc 0; `make test` rc 0, 22 suites; 84 HASH lines; 44 replay files OK. |
| The replay corpus | Every `tests/replays/r*.krpl` (19 rooms) is a 4 bytes/tick record log: dir, fire, verb, arg. Fed line by line through `session_tick_line`, with `verb_commit(world, verb, arg)` after each line whose verb is not 0, **all 19 reach the hash in their `.hash` file**, fork rooms or not. `room_compile` must get room id 0. |
| Live play | With the logged verbs left out, 13 of the 19 rooms still win: the FORK and JOIN gestures come from the fire line itself. r03, r06, r09, r10, r11 and r12 do not: nothing in the session commits JUMP, FORBID, a plain mutex claim or a requester button from live input. That is a later round and the owner's call. |
| The drawing trap | `r_append_ui` returns false unless `r_draw` ran in the same frame, and its quads are drawn only by `r_overlay`. A frame without both is **black, with rc 0 and no validation message**. The hub path in `render_frame` calls neither. A zeroed `RScene` (no vertices, no draws) set with `r_set_scene` makes `r_draw` legal and draws nothing itself. |
| The stack at HEAD | On AROS `run_engine` needs 523,872 bytes of stack (`-fstack-usage`, `-O2`); `Session` alone is 234,248. The engine's own startup check accepts 262,144. With D232 the prototype needs 6,000. |
| Headless frames at HEAD | `build/linux/kitty --headless --frames 300 --dump 0,30,150,299 --out DIR [--look build/look/l2.lookbin]`, rc 0, `validation_messages=0`, first 16 hex digits of each file's sha256: default `878c26097f01fc0c 107a3610eb71819a 43998564db836431 1934b465645ac710`; l2 `f2108fdf2f6d3ee0 b471796a113d7599 8608a5863ea0ab71 5ed26c61c9326524`. |
| Room frames with this design | See the table under S-picture. |
| AROS build | `. Docs/Development/aros-env.sh`; `make aros` rc 0; its `aros-gates:` line `und=0 r12=0`; aros_lint 0 ERR. |
| Vulkan4AROS audit | `bash ~/Work/projects/Vulkan4Aros/scripts/aros_audit.sh` (its tree moves; any commit): `Audit complete: 0 error(s), 0 warning(s)`. If it can't run, the gate is BLOCKED. |

If your result disagrees with a room-frame hash below but every pixel check passes, look for the
difference in your code first; if it still disagrees after 20 minutes, report both and go on.

## Design deltas (D232–D236 are new — implement exactly; list them in the report)

**D232 — the engine's large state leaves the stack.** One struct in `main.cpp`, allocated once in
`run_engine` through `plat_alloc_fn(plat)`, zeroed with `memset`, and never freed. It holds what
`run_engine` keeps as locals today: the `Session`, the hub's state, fields and definition, both
`RoomBin`s, both `RoomSource`s, both `World`s, `SeqState`, `SeqDef` and `RunArgs`. A failed
allocation logs `engine_state=failed` and ends with rc 4. Nothing else changes: without `--room`
every frame and every log line stays as it is.

**D233 — `src/roomview/`, a pure module.** It reads the World and fills a `UiFrame` (`menu.h`); no
platform call, no Vulkan, no allocation, no write to the World.

    struct RoomLayout { u32 cell, ox, oy; };
    bool room_layout(u32 w, u32 h, RoomLayout* out);
    u32  room_quads_max(const World&, u32 w, u32 h);
    bool room_frame(const World&, u32 w, u32 h, bool recording, UiFrame* out);

- **Layout:** `cell = min(300 / w, 236 / h, 24)` in whole pixels; refuse (false) a zero size, a
  size above `GRID_W` x `GRID_H`, or `cell < 4`. `ox = (320 - w*cell) / 2`,
  `oy = (256 - h*cell) / 2`, integer division.
- **Quads:** all are rects (`nrect == nquad`), drawn in exactly this order, later ones on top.
  "A mark of n/8" is a centred square n/8 of a cell wide, in floats, with no rounding.

| # | What | Shape | Palette |
|---|---|---|---|
| 1 | Floor | one rect over the whole room | 0 |
| 2 | Walls | row by row, one rect for each horizontal run of wall cells | 1 |
| 3 | Goal (`pad[0]`, `K_GOAL`) | mark 6/8 | 6 |
| 4 | Gates with `pos != 0` | mark 8/8 closed, 2/8 open (`gate_open`) | semaphore 10, mutex 9, requester 11, forkjoin 8 |
| 5 | Pedestals (`pad[2..9]`, `K_PEDESTAL`) | mark 8/8, then mark 6/8 on it | 9; then free 0, held by Kitty 7, held by a clone 5 |
| 6 | Requesters with `id != 0` | mark 4/8 | 11, resolved 3 |
| 7 | Entities | mark 6/8 at their Q16.16 position | block 2, patrol 14 |
| 8 | Active clones | mark 5/8 at `cur_x, cur_y` | 5 |
| 9 | Kitty | mark 4/8 at `cell_x, cell_y` | 7 |
| 10 | Wait lines, only with `WF_LOCKS`: for each `lock_waits` entry, from the waiter's cell centre to the holder's | a 2-pixel-thick horizontal rect at the waiter's y, then a vertical one at the holder's x, each reaching 1 pixel past both ends; a rect is left out when that distance is 0 | 13; all 14 when `lock_deadlock` |
| 11 | Border: win, else lose, else recording, else none | four rects from 4 to 1 pixels outside the room: top and bottom over the full width with corners, then left and right between them | win 6, lose 14, recording 5 |

- `room_frame` returns false if the layout is refused or a quad did not fit; it never writes past
  `UI_QUAD_MAX`.
- **`room_quads_max`** is an upper bound for every later tick of that room: floor, wall runs, goal,
  Kitty and 4 border rects; 1 for each gate, requester and entity; 2 for each pedestal; with a
  forkjoin gate also `MAX_CLONES`, and with `WF_LOCKS` as well `2 * MAX_CLONES` more.

**D234 — the keys.** `platform.h` gets `PLK_FIRE = 7`, Space (`SDL_SCANCODE_SPACE`,
`RAWKEY_SPACE`). The module gets one more pure function,
`void room_keys(const PlatEvent* ev, u32 count, EventSink* out)`: `PEV_KEY` events of the four
arrows become `PEV_DIR` with N/E/S/W and the same press/release, `PLK_FIRE` becomes `PEV_FIRE`
with `a` 1 or 0; everything else is dropped. The engine hands `out` to `session_poll`, never to
the World directly.

**D235 — `--room FILE [--room-log FILE]`** in `main.cpp`:

- `--room` with `--tier-probe`, `--bench` or `--seq`, and `--room-log` without `--room`: usage,
  rc 2. Both options appear in the usage text. `--look`, `--palette`, `--splash`, `--menu-open`,
  `--dump` and `--music` keep working with it.
- The room is parsed, compiled with id 0 and loaded into the engine's `Session` before any Vulkan
  object exists. A refusal logs `room_refused path=<path> reason=<parse|size|quads|log>`, rc 2.
  `quads`: `room_quads_max` is above `UI_QUAD_MAX`. `log`: the file can't be read, is empty, is
  not a multiple of 4 bytes, or has a reserved bit set (dir & 0xF0, fire & 0xFE).
- A loaded room logs `room name=<name> size=<w>x<h> log=<records>`.
- The scene is a zeroed `RScene` instead of the M0 scene, and the `room_tris=` line is not logged.
  Each frame: `r_begin`, `r_draw`, one `r_append_ui` (the room; or the settings menu alone while
  it is open), `r_overlay`, `r_present`. Mind the drawing trap in the facts.
- **Order:** frame i shows the World after i ticks: draw, then step, in both `run_frames` and
  `run_seconds`.
- **A step** is `session_tick`; with a log it is the next record through `session_tick_line`, then
  `verb_commit` if its verb is not 0. After the last record, or after a win or a loss, a replay
  steps no more. With a log, the keys are ignored.
- An open menu or a showing splash pauses the room, and while either shows, the session's `in.dir`
  and `in.fire` are set to 0 so no key sticks.
- In room mode the `h` key and the pie menu do nothing.
- After the `ticks=` line at the end, log
  `room_end ticks=<head.tick> win=<n> lose=<n> hash=<%016llx of hash_state>`.

**D236 — `tests/t-roomview.cpp`**, in the style of the other suites (`checks=N fails=0`, no
Vulkan), added to `TESTS`, to the `test` loop and to `test-ubsan`. Check at least:

- Layout: 8x3 gives 24 at 64,92; 14x5 gives 21 at 13,75; 16x5 gives 18 at 16,83; 0x5, 129x5 and
  128x5 (cell 2) are refused.
- For **every** room in `tests/rooms/` (named in a table in the test): `room_frame` is true, its
  quad count at tick 0 is at most `room_quads_max`, and that is at most `UI_QUAD_MAX`. Three exact
  pairs, count at tick 0 and bound: r22_fork_puzzle 15 and 35, r25_two_locks 13 and 17,
  r12_mixed 15 and 19.
- The World's bytes are unchanged by `room_frame`.
- Limits: a hand-made World with more quads than `UI_QUAD_MAX` returns false with
  `nquad <= UI_QUAD_MAX`, and nothing past the frame is written (guard bytes).
- A gate mark shrinks when its gate opens; a pedestal's inner colour for all three holders.
- Wait lines: a hand-set World with two clones waiting on each other draws them in palette 14;
  one waiting clone in 13; waiter and holder in the same row give one rect, not two.
- Borders: none, recording, win, lose, and win over recording.
- Keys: every arrow and Space, press and release; an unknown key and a mouse event are dropped;
  then through `session_poll` and 8 `session_tick`s in r01_corridor, holding Right moves Kitty
  exactly one cell.
- One replay in the test itself: r22_fork_puzzle's log through a Session (kept `static` in an
  array, not on the stack), `room_frame` true on every tick and never above the bound.

## Work items

1. **W0** — script 0 (`build/m3w/s0.sh`): record HEAD and tree, check both equal the pins and that
   `git status --porcelain` is empty. Write the report skeleton.
2. **W1** — the reading (at most 20 minutes); fill report section 7.
3. **W2** — D232 alone; then S-frames. It must not move a frame.
4. **W3** — D233, D234, D236; S-lint, S-view.
5. **W4** — D235; S-room, S-picture, S-refuse.
6. **W5** — S-host, S-hash, S-ubsan, S-frames again, S-aros, S-stack, S-v4a, the plants, S-clean;
   then the census and the report.

## Known-bad plants (each in its own copy under `build/m3w/plant/<name>/`, never in the live tree)

(a) the `r_draw` call is left out of the room frame → S-picture FAILs (while S-room still passes);
(b) the logged verbs are not committed → S-room FAILs on r12_mixed; (c) `gate_open` is ignored →
t-roomview FAILs; (d) the `UI_QUAD_MAX` check is removed → t-roomview FAILs. S-canfail needs all
four; each is a one-line change and only its own test needs to run.

## Acceptance gates (each output in `build/m3w/logs/<name>.out`)

| Gate | Command | PASS when |
|---|---|---|
| S0.pin | script 0 | HEAD `a5e868f8e8e920ded1f05cf1fac507cea9d4a5fb`, tree `2401e2e7e3a610e1e53518204cf940ea9f907ea0`; tree clean at start (stops the round on FAIL) |
| S-lint | `build/tools/kitty-lint src` | rc 0 |
| S-view | `build/tests/t-roomview`, run twice | rc 0, `fails=0`, both runs byte-identical |
| S-room | for each of the 19 `tests/replays/r*.krpl`, `build/linux-debug/kitty --headless --frames <records + 1> --room tests/rooms/<name>.room --room-log <krpl>` | all 19: rc 0, `win=1`, `validation_messages=0`, and the `room_end` hash equals the one in `<name>.hash` |
| S-picture | the runs and pixels below, on `build/linux/kitty` | every pixel equal; the frame hashes equal |
| S-refuse | a missing room, `tests/rooms-bad/bad_mutex_retry.room`, a `.hash` file as the log, `--room-log` alone, `--room` with `--bench` | each rc 2, the first three with their `room_refused` line |
| S-host | `make test` | rc 0, every suite rc 0 (23 suites) |
| S-hash | the sorted HASH lines of the 22 existing suites | equal to `m3w_base/hash_lines.txt` (84 lines) — **a stop gate** |
| S-replays | `sha256sum -c m3w_base/replays.sha256` inside `tests/replays/` (don't run `make replays`) | 44 OK |
| S-ubsan | `make test-ubsan` | rc 0, t-roomview among the suites it runs |
| S-frames | headless frames default and `--look build/look/l2.lookbin`, without `--room` | prefixes equal the fact exactly, `validation_messages=0` |
| S-canfail | plants (a)–(d) | each FAILs its check |
| S-clean | `git diff --stat` and `git status --porcelain` before and after the plants | identical |
| S-aros | `. Docs/Development/aros-env.sh && make aros`; then `python3 -I ~/.agents/skills/aros-architecture/aros_lint.py --kind exe build/aros/kitty` | rc 0; the `aros-gates:` line `und=0 r12=0`; 0 ERR |
| S-stack | the AROS compile command of `src/app/main.cpp` (copied from the `make aros` output) with `-fstack-usage` added and the output under `build/m3w/` | `run_engine`, `run_frames` and `run_seconds` each below 32,768 bytes |
| S-v4a | `bash ~/Work/projects/Vulkan4Aros/scripts/aros_audit.sh` (read-only; temp files only under /tmp) | runs to its summary line with 0 errors; if it can't run: BLOCKED with the reason, never PASS |

**S-picture.** Frames are 320x256, 4 bytes a pixel in the order B, G, R, A. With
`--room tests/rooms/r22_fork_puzzle.room --room-log tests/replays/r22_fork_puzzle.krpl
--frames 181 --dump 0,90,180`:

| Frame | x, y | What | B, G, R, A |
|---|---|---|---|
| 0 | 44, 106 | Kitty | 96, 196, 236, 255 |
| 0 | 254, 106 | goal | 128, 168, 104, 255 |
| 0 | 107, 127 | closed gate | 148, 96, 56, 255 |
| 0 | 20, 80 | wall | 120, 96, 88, 255 |
| 0 | 70, 106 | floor | 56, 40, 36, 255 |
| 0 | 5, 5 | outside | 0, 0, 0, 255 |
| 180 | 160, 72 | win border | 128, 168, 104, 255 |

First 16 hex digits of each dumped file's sha256, `--frames` = records + 1:

| Room | `--dump` | Hashes |
|---|---|---|
| r05_two_patrols | 0,58,117 | `4ed276fac0c0c85d 279ae26a5fdd5dbf 69b232c3a8d025d4` |
| r12_mixed | 0,61,122 | `ed90449007a2196d 849e75241307a183 fd6ac0923a86f51c` |
| r22_fork_puzzle | 0,90,180 | `b40fee9bf6a905b4 fe0d012ee39b5a9d b0cee5427b6e2e3e` |
| r43_forkjoin | 0,65,130 | `d78bbd66b9d0443c e6c44275302a4f84 b6d8c5a3fd1f6ffc` |

`build/m3w/census.txt` lists one line per gate (the latest run only) and ends
`CENSUS chain ok gates=<n> pass=<n> fails=<n> blocked=<n>`.

## Report (`build/m3w/report.md`)

1. The census, copied from `census.txt`.
2. FAIL and BLOCKED gate lines, copied, nothing appended.
3. D232–D236 as implemented, one line each with file paths; line counts per file; the three
   S-stack numbers.
4. Each plant: what it changes, the gate it breaks, the FAIL line.
5. Files changed, from `git status --porcelain`, and the full `git diff --stat`.
6. Departures from this prompt: each one, or "none". The windowed run is **not tested** in this
   round; say so.
7. Reading and research (at most 40 lines): each skill read, each wiki article read (both wikis),
   each design source, web page or file relied on, with the fact it gave.

## Stop conditions

Stop the round and report when: script 0 fails; any step would need something outside the
authorization block; S-hash shows any change to the 84 baseline lines, or S-frames moves, and you
can't find the cause in your own change within 20 minutes; or a test exposes a defect in existing
code outside D232–D235: keep the test, mark FAIL, report the line; don't fix it.
