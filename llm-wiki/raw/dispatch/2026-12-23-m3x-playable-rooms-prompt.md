# M3x dispatch prompt: playable rooms

> Source: Docs/Development/dispatch/m3x_playable_rooms_opencode_prompt.md and m3x_playable_rooms_gates.sh (gitignored; the prompt below is the committed copy), dispatched in the Kitty Claude Code session
> Collected: 2026-12-23
> Published: 2026-12-23

On 2026-12-23 the owner asked for a review of the work landed since `a5e868f` (M3v, the r22 and r33
PARs, M3w, `tools/gates.sh`) and then said "Dispatch it" to the round proposed from its findings.

## The review of d8ea101 that led to it

- `tools/gates.sh` on `d8ea101`: 9 of 9 PASS in 44 seconds.
- Live keys, not tested in M3w: the real windowed loop, on SDL's offscreen driver with injected key
  events, wins r01_corridor and r21_fork_intro (a FORK included), 0 validation messages. No physical
  keyboard and no AROS run.
- While a FORK thread is recorded the picture stands still: r22 frames 50, 58, 66 and 73 are
  identical. The player cannot see the clone being recorded.
- With the verbs taken out of the logs, 16 of the 22 rooms still win; r03, r06, r09, r10, r11 and r12
  do not.
- There is no retry key.
- `room_quads_max` is not a bound once a requester is cancelled: the cancel makes a wall. r10 draws
  13 quads against 12, r12 20 against 19. Harmless today: the cap is 160.
- `tools/gates.sh --update` writes baselines even when another gate failed.

## Before the dispatch

A throw-away prototype of D237 to D239 (about 60 lines) passed all standard gates. In all 7 forkjoin
rooms the preview ends in the cell the real clone reaches with Kitty standing still. The round's own
gate (reference pictures while recording, and R pressed in the windowed loop) passes on the prototype
and fails on plain `d8ea101`.

## Launch

`tools/h2/h2_dispatch_launch.sh --out build/m3x-run --ref d8ea101 --model
nvidia/qwen/qwen4-35b-a3b`, started 2026-12-23 at about 08:04, limit 3 hours. The first brief written
from `tools/h2/BRIEF_TEMPLATE.md`: no gate table; the launcher runs the gates on the patch.

## The prompt as dispatched

# opencode prompt: Kitty, **M3x** (playable rooms: see the clone you record, R starts the room again) (2026-12-23)

## Owner authorization (read first; opencode never edits this block)

    PHASE: M3x (host only). M3w lets a player play a room, but while a FORK thread is recorded the
           picture stands still, so the player steers a clone nobody can see; and after a loss or a
           dead end the only way back is to restart the program.
    BOOTS GRANTED: 0
    GPU: host lavapipe only: VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.json on every command
           that creates a Vulkan instance. Never the NVIDIA or the RADV driver.
    WRITE: ~/Work/Kitty/ at d8ea101, only: src/roomview/roomview.h, src/roomview/roomview.cpp,
           src/app/main.cpp, src/include/platform.h, src/platform/linux/plat.cpp,
           src/platform/aros/plat.cpp (one key each), tests/t-roomview.cpp, tools/gates.sh (D240
           only). Anything else goes under build/m3x/.
    DO NOT EDIT: everything else, in particular src/session/, src/sim/, src/snapshot/, src/input/,
           src/ui/, src/render/, tests/rooms/, tests/replays/, tests/gates/, Makefile, llm-wiki/.
    GIT: read-only. PACKAGES: install nothing. WEB: read-only; post nothing.
    OTHER REPOS (Vulkan4AROS, aros-up, Opencode), ~/.claude/, ~/.agents/: read-only.

Don't ask for, infer, widen or grant any authorization yourself. If the work needs something
outside this block, stop that item and say so in the report.

## How to work

- Use all relevant skills: `karpathy-guidelines` and `karpathy-llm-wiki`; `aros-development` and
  `aros-architecture` for the AROS key.
- Consult the Kitty wiki (`llm-wiki/wiki/index.md`; the M3v and M3w sections of
  `wiki/process/m3-implementation.md`) and, for the AROS key, the Vulkan4AROS wiki
  (`~/Work/projects/Vulkan4Aros/llm-wiki/index.md`). The Vulkan4AROS audit script
  (`scripts/aros_audit.sh` there, read-only) is not needed: nothing here touches that repo.
  Research on the internet only if these fall short.
- Read at most 20 minutes before the first edit: `src/roomview/roomview.{h,cpp}`; in
  `src/app/main.cpp` `render_room`, `room_step`, `run_frames`, `run_seconds`, `EngineState` and
  the `--room` part of `run_engine`; `src/session/session.{h,cpp}`; `clone_step`,
  `sim_clone_spawn`, `sim_clone_feed` in `src/sim/sim.cpp`; `tests/t-roomview.cpp`.
- One small working step at a time. The session can end at any moment; what is on disk counts.
- **Quick check, after each step:**
  `make -s linux tools tests && build/tools/kitty-lint src && build/tests/t-roomview`
- Don't run the full gates (`tools/gates.sh`, `make test-ubsan`, `make replays`, `make aros`, the
  room check). They run by themselves on your patch after the session.
- Every file ends with a newline. No comment in `src/` has the word "new" or "delete" before a
  space (L7). No `static Type name;` in `src/` (L5).

## Facts (measured at d8ea101, on a throw-away prototype of this design: about 60 lines)

| Fact | Measured |
|---|---|
| The gap | r22_fork_puzzle replayed with `--room-log`: frames 50, 58, 66 and 73, all while recording, are byte-identical. |
| The record | While recording, `Session::world` does not advance. The lines are in `store.fork[fork_slot]`, `rec_len` of them; `fork_read(forks[i], n, line)` reads one and takes a non-const `ForkRec&`. `Session::forks` goes up by one with each recording opened. |
| The preview is true | In all 7 forkjoin rooms, the preview of D237 ends in the cell the real clone reaches when the same lines play with Kitty standing still. |
| A wrong bound | `verb_commit(V_REQUESTER_CANCEL)` makes a wall of the cell in `RequesterRec::seal`. r10_requester then draws 13 quads (recording border included) against `room_quads_max` 12, r12_mixed 20 against 19. |
| AROS key | `RAWKEY_R` is in `devices/rawkeycodes.h` (0x13), which `plat.cpp` already uses. |
| Key repeat | A held key arrives as repeated presses with no release between them. |
| Untested room | `k_rooms` in `tests/t-roomview.cpp` lists 21 rooms; `r26_clone_lock` is missing. |

First 16 hex digits of the sha256 of dumped frames (`build/linux/kitty --headless --frames <n> --room
tests/rooms/<r>.room --room-log tests/replays/<r>.krpl --dump <list> --out <dir>`, started with
`env -u KITTY_FOG -u KITTY_POINTLIGHTS -u KITTY_RESOLUTION`):

| Room, `--frames` | Frame: hash |
|---|---|
| r22_fork_puzzle, 155 | 50: `b16e78af89f20f51`, 58: `db0e91120ba5e4e1`, 66: `1ed0594932a7a723`, 73: `478b33777131f2a4`; not recording, unchanged: 20: `82c79e16c2f8a29c`, 90: `7663a0de7b0b4af0`, 154: `b0cee5427b6e2e3e` |
| r26_clone_lock, 127 | 27: `617d06655005d331`, 36: `49c3cfca946589c6`, 50: `d9e266afc33fc09d`; unchanged: 20: `a9f530a08d5f16f4`, 73: `055ba5134b75fc1f`, 126: `ed2ea302f34f88d0` |

## Design (D237 to D240: implement exactly)

**D237: the preview.** While a recording is open, the engine draws a second World, the preview: a
copy of the room at the fork moment in which the clone acts out the lines recorded so far. When
the recording ends, the drawing goes back to the real World. In `src/roomview/`, pure as the rest:

    struct RoomGhost { World w; u32 slot, len, id; bool on; };
    void ghost_update(RoomGhost& g, const World& w, ForkRec* forks,
                      u32 slot, u32 len, u32 id, bool recording);

- Not recording, or `slot >= MAX_CLONES`: `on = false`, return.
- Start afresh when it was off, when `id` or `slot` changed, or when `len < g.len`: copy `w`,
  `len = 0`, `on = true`, and `sim_clone_spawn(g.w, slot, w.head.tick, FORK_TICKS, x, y)` at
  Kitty's cell in Q16.16.
- Then one tick for each line from `g.len` to `len`: feed every active clone with
  `cursor < length` its line at `cursor` from `forks[i]`, `tick(g.w, idle line)`, and set
  `g.w.player.lose = 0` (Kitty stands still in the preview; her death there means nothing).
- `render_room` calls it with the Session's `store.fork, fork_slot, rec_len, forks` and hands
  `room_frame` the preview's World while `on`, the Session's otherwise. `recording` stays the
  Session's flag. The Session and its World are never written.
- The `RoomGhost` lives in `EngineState` (D232), not on the stack.

**D238: R starts the room again.** `PLK_RETRY = 8` in `platform.h`, R on both platforms
(`SDL_SCANCODE_R`, `RAWKEY_R`). In `src/roomview/`, pure:
`bool room_retry(const PlatEvent* ev, u32 count, bool* down);` is true when the events hold a press
of the key while `*down` is false; it keeps `*down` up to date, so a held key counts once. In room
mode, not paused and without `--room-log`, in `run_frames` and `run_seconds`, after the keys are
polled: `session_init`, `session_load_room` with the engine's compiled `RoomBin`, preview off,
`room_done = false`, and the line `room_retry n=<count>`. It works after a win, after a loss, and
while recording. `room_keys` keeps dropping the key.

**D239: a true bound.** `room_quads_max` counts one more for each requester whose `seal` is not 0.
Correct the comment in `roomview.h` with it.

**D240: `tools/gates.sh --update`** writes no baseline when a gate of the run did not pass: it
prints which file it left alone and why, and exits 1. Change nothing else in that script.

## Tests to write (in `tests/t-roomview.cpp`)

- `r26_clone_lock` joins `k_rooms`; the exact bound of r12_mixed becomes 20 (r22 35 and r25 17 stay).
- After every requester of r10_requester and r12_mixed is cancelled, the count with the recording
  border is within the bound taken before.
- Preview: replay the logs of r22_fork_puzzle and r26_clone_lock through a Session up to the
  commit, updating the preview each tick. The Session's World is byte-identical before and after
  each update. Then feed the Session as many idle lines as were recorded: the real clone is in the
  preview's cell.
- Preview: off when not recording; a second recording (another `id`) starts afresh; updating line by
  line and all at once give the same World.
- Preview: a patrol that walks over Kitty's cell does not stop it (a hand-made World).
- Retry: press, repeated presses, release, press gives true, false, false, true; other keys give
  false; a room played, then `session_init` and `session_load_room`, has the hash of a fresh one.
- Large objects (Session, World, RoomSource) go in `static` arrays, not on the stack.

## Report (`build/m3x/report.md`, at most 40 lines)

1. What is done, per D number, and what is not.
2. Departures from this prompt, or "none".
3. Anything found in existing code that looks wrong: file and line; don't fix it.
4. Skills, wiki pages and web pages used, one line each.
