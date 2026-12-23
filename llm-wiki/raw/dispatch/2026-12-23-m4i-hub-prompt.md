# M4i dispatch prompt: the whole game, chapters entered from the hub

> Source: Docs/Development/dispatch/m4i_hub_opencode_prompt.md and m4i_hub_gates.sh (gitignored; the prompt below is the committed copy), dispatched in the Kitty Claude Code session
> Collected: 2026-12-23
> Published: 2026-12-23

The owner asked "dispatch the next most logical task to Opencode, same rules", and chose: "Walk Kitty there"
(not the recommended "Pick a building"), "After the one before (Recommended)" for unlocking, and "First time
room 1, later hub (Recommended)" for a start without options. Sent to `basalt/qwen4` at pin 6ec07b0.

---

# opencode prompt: Kitty, **M4i** (the whole game: chapters 1 to 4, entered from a walkable hub) (2026-12-23)

## Owner authorization (read first; opencode never edits this block)

    PHASE: M4i (host only). Only one chapter can be played, and only with --chapter. The hub is a
           picture nobody can enter. This round adds chapters 2 to 4, lets Kitty walk in the hub and
           enter a chapter there, and makes a start without options play the game.
    BOOTS GRANTED: 0
    GPU: host lavapipe only: VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.json on every command
           that creates a Vulkan instance. Never the NVIDIA or the RADV driver.
    WRITE: ~/Work/Kitty/ at 6ec07b0, only: data/chapters/ch2.chapter, ch3.chapter and ch4.chapter
           (new files), tools/room_parse.h, tools/room_parse.cpp, src/include/hub.h,
           src/hub/hub.cpp, src/ui/menu.h, src/ui/menu.cpp, src/app/main.cpp, tests/t-hub.cpp,
           tests/t-menu.cpp, tests/t-roomview.cpp. Anything else goes under build/m4i/.
    DO NOT EDIT: everything else, in particular src/sim/, src/session/, src/save/, src/render/,
           src/platform/, tests/hub/, tests/rooms/, tests/gates/, Makefile, llm-wiki/.
    GIT: read-only. PACKAGES: install nothing. WEB: read-only; post nothing.
    OTHER REPOS (Vulkan4AROS, aros-up, Opencode), ~/.claude/, ~/.agents/: read-only.

Don't ask for, infer, widen or grant any authorization yourself. If the work needs something
outside this block, stop that item and say so in the report.

## How to work

- **Edit early.** Order: D264, D265, D267, D266; each with its tests, and build after each. Read files
  in parts, with grep and line ranges; never read `src/app/main.cpp` or a wiki page whole, and never
  a file twice. The session can end at any moment; what is on disk counts.
- Skills: use all relevant ones: `karpathy-guidelines`, and `karpathy-llm-wiki` to look something up.
  `aros-development` and `aros-architecture` only if you touch AROS code; this round should not.
- The wiki (`llm-wiki/wiki/index.md`), the Vulkan4AROS wiki
  (`~/Work/projects/Vulkan4Aros/llm-wiki/index.md`), its audit script (`scripts/aros_audit.sh`,
  read-only) and the internet are there if the facts below fall short. They should not.
- **Quick check, after each step:** `make -s -j8 linux tools tests && build/tools/kitty-lint src &&
  build/tests/t-hub && build/tests/t-menu && build/tests/t-roomview`
- Every manual run with `--game` or `--chapter` gets `--save-root build/m4i/<dir>`. Make that folder
  first: `sv_save` does not make the root. Never start the engine without options or `--headless`: it
  would open a window on the owner's screen.
- Don't run the full gates (`tools/gates.sh`, `make test-ubsan`, `make replays`, `make aros`, the
  room check). They run by themselves on your patch after the session.
- Every file ends with a newline. No comment in `src/` has the word "new" or "delete" before a
  space (L7). No `static Type name;` in `src/` (L5). Warnings are errors.

## Facts (measured at 6ec07b0 on a throw-away prototype: about 270 lines, all gates pass)

| Fact | Where |
|---|---|
| `chapter_bit`, `chapter_resume`, `ChapterDef` | tools/room_parse.{h,cpp}, end |
| The hub file's places in order: clock 2,2; shop 9,2; well 2,6; gate 9,6. A 12x9 plaza with a wall border | tests/hub/hub_v0.hub |
| `hub_frame` puts the backdrop in quad 0, the floor in quad 1, then the places from quad 2; rects only; cells of 20 pixels from 40,38 | src/hub/hub.cpp, end |
| `step_dx`, `step_dy`, `step_bit` (N, E, S, W) | hub.cpp, top |
| `sim_wall_at(world, x, y)`; `TICKS_PER_CELL` is 8 | src/include/sim_types.h |
| **t-hub links neither menu.o nor font.o**, and the Makefile is not yours: hub.cpp must not call menu.cpp | Makefile |
| `hint_frame` adds nothing once the frame holds text, so call it before any text | src/ui/menu.cpp |
| `room_mode` is true for `--room` and `--chapter`. In it `render_room` draws and a fresh FIRE comes from `room_press(..., PLK_FIRE, &a.fire_down)`, already computed as `fire` in both loops when `a.chapter` is set | main.cpp, `run_frames` and `run_seconds` |
| `a.session->in.dir` holds the held direction bits after `session_poll`; it is zeroed while the menu is open | main.cpp |
| `room_goto(a, i)` opens room i of `a.chapter`, logs `chapter_room` and starts the hint | main.cpp |
| `in_hub` already exists for the test scene (key H, `render_frame`). Room mode ignores H; keep both as they are | main.cpp |
| `ra.in_hub = false` and other fields are set late in `run_engine`, after the chapter block | main.cpp |
| All nine rooms of chapters 2 to 4 were won by keys alone | prototype |

## Design (D264 to D267: implement exactly; the gate reads these names and log lines)

**D264: chapters 2 to 4.** Files like `ch1.chapter`, in this order:
ch2 = r21_fork_intro, r22_fork_puzzle, r23_fork_timing; ch3 = r31_join_intro, r32_join_wait,
r33_join_merge; ch4 = r24_lock, r25_two_locks, r26_clone_lock.
`u32 chapter_won(const ChapterDef& c, u64 flags)` in room_parse: how many of its rooms are won. A chapter
is finished when that equals `c.count`.

**D265: Kitty walks in the hub** (`hub.h`, `hub.cpp`; pure).
- `struct HubKitty { u32 x, y, timer, dir; };`
- `void hub_kitty_init(HubKitty&, const HubDef&, u32 place)`: on that place's cell, timer and dir 0.
- `void hub_kitty_tick(HubKitty&, const World&, u32 rw, u32 rh, u8 dirs)`: count a timer above 0 down; if it is
  still above 0, return. Then the first set bit of `dirs` in the order N, E, S, W picks a cell; outside the
  room or a wall: nothing. Else x and y move there at once, `dir` is the index 0 to 3 and `timer` is
  `TICKS_PER_CELL`. A held key so walks one cell per 8 ticks. Residents don't block her.
- `int hub_kitty_place(const HubKitty&, const HubDef&)`: the place on her cell when `timer` is 0, else -1.
- `struct HubGame { HubKitty kitty; u32 count; struct { u8 open, won, rooms; } ch[HUB_MAX_PLACES]; };`
  Place i is chapter i + 1.
- `void hub_game_frame(const HubState&, const HubDef&, const HubGame&, UiFrame* out)`: `hub_frame`, then the
  square of every place without an open chapter gets palette 12, then Kitty: a 14x14 square in palette 13
  with a 10x10 one in palette 7 centred in it, centred in her cell, and shifted back along her step by
  `timer * 20 / 8` pixels. Rects only, `nrect == nquad`. `HubState` and `hub_hash` do not change.

**D266: the game** (`main.cpp`).
1. `--game`, in the usage text, and **no arguments at all (`argc <= 1`)** play the game. `--game` with
   `--chapter`, `--room`, `--tier-probe`, `--bench` or `--seq` is a usage error (rc 2). `--save-root` needs
   `--chapter` or `--game`.
2. The start is `--chapter`'s, for `data/chapters/ch1.chapter` to `ch4.chapter` (one per hub place): every
   file parsed and every room opened once, `chapter_refused` or `room_refused` with rc 2, then the save.
   Keep the four `ChapterDef` in `EngineState`, not on the stack.
3. A chapter is open when it is the first, or the one before it is finished.
4. With no flag set, the game starts in chapter 1, room 1 (`chapter_room n=1 ...`, as `--chapter` does). Else
   it starts in the hub, and no `chapter_room` line is logged.
5. Entering the hub: Kitty stands on the place of the first chapter that is not finished, or on the last
   place when all are; log `hub=open at=<place name>`.
6. In the hub, per tick: `hub_tick`, `hub_kitty_tick` with `session->in.dir`, and the hint counts down. An open menu
   or the splash pauses it, like a room. A fresh FIRE press on an open chapter's place logs
   `hub=close chapter=<name>` and goes to that chapter's `chapter_resume` room with `room_goto`. FIRE elsewhere or
   at a closed place, and the restart key, do nothing.
7. After a chapter's last room, the FIRE that logs `chapter_end` goes to the hub. With `--chapter` nothing
   changes.
8. The hub's picture: `hub_game_frame`, then `hint_frame` while the hint shows, then at a place
   `caption_frame("<name> <won>/<rooms>", "fire: enter")` when it is open, `caption_frame("<name> closed", "")`
   when not. An open menu is drawn as in a room, with its background.

**D267: the menu** (`menu.h`, `menu.cpp`).
- `MenuState` gets `u8 hub`. While it is set MAIN has a row WORKBENCH right after CONTINUE; every other row keeps
  its order. Choosing it closes the menu and sets `act` to `MENU_DO_HUB`. Add the item and the act at the end of
  their enums. `menu_rows`, `menu_item` and the return from another page to its row in MAIN must fit all four
  combinations of `saves` and `hub`.
- The engine sets `hub` in `menu_fill` when a room of the game plays, not in the hub. `MENU_DO_HUB` goes to the hub.
- In the game the save slots show `ALL <won>/<rooms>` over all chapters. LOAD and NEW start as in D266.4.
- `void caption_frame(const char* line1, const char* line2, UiFrame* out)`: two lines, small letters shown as capitals,
  centred at x 160, at y 208 and 222, palette 13; only text is added.

## Tests to write

- `t-roomview`: `chapter_won` for no flags, some, all, and another chapter's flags; ch2 to ch4 parse, with three
  rooms each.
- `t-hub`: a step takes 8 ticks and a held key walks 3 cells in 24; a wall stops her; N wins over E; a place counts
  only with timer 0; `hub_game_frame` has `nrect == nquad`, dark closed places, and Kitty's rect shifted in a step.
- `t-menu`: rows and items for the four `saves`/`hub` combinations; ESC from CONTROLS lands on CONTROLS in each;
  WORKBENCH sets the act and closes; `caption_frame` adds glyphs only, and stays within `UI_QUAD_MAX`.

## Report (`build/m4i/report.md`, at most 40 lines)

1. What is done, per D number, and what is not.
2. Departures from this prompt, or "none".
3. Anything found in existing code that looks wrong: file and line; don't fix it.
4. Skills, wiki pages and web pages used, one line each.
