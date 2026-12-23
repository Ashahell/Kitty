# M4e dispatch prompt: chapter play and the hub screen

> Source: Docs/Development/dispatch/m4e_chapter_play_opencode_prompt.md and m4e_chapter_play_gates.sh (gitignored; the prompt below is the committed copy), dispatched in the Kitty Claude Code session
> Collected: 2026-12-23
> Published: 2026-12-23

The owner asked "dispatch the next most logical task to Opencode, same rules". All twelve ch1 rooms could
be won with the keys, but each was started by hand and winning led nowhere. A prototype of about 160
lines passed all 10 gates first.

Chosen in the session, not by the owner: fire goes on after a win and starts the room again after a loss;
the game stays on the last room when the chapter ends.

## Launch

`tools/h2/h2_dispatch_launch.sh --out build/m4e-run --ref cd57cea --model basalt/qwen4`, started
2026-12-23 at about 13:07. The local Basalt server, because the hosted Qwen had stalled in M3z.

## The prompt as dispatched

# opencode prompt: Kitty, **M4e** (chapter play: rooms in order; the hub draws) (2026-12-23)

## Owner authorization (read first; opencode never edits this block)

    PHASE: M4e (host only). A room is started by hand with --room and winning it leads nowhere.
           This round plays a chapter's rooms in order, and repairs the black hub screen.
    BOOTS GRANTED: 0
    GPU: host lavapipe only: VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.json on every command
           that creates a Vulkan instance. Never the NVIDIA or the RADV driver.
    WRITE: ~/Work/Kitty/ at cd57cea, only: data/chapters/ch1.chapter (a new file),
           tools/room_parse.h, tools/room_parse.cpp, src/roomview/roomview.h,
           src/roomview/roomview.cpp, src/hub/hub.cpp (hub_frame only), src/app/main.cpp,
           Makefile (D252 only), tests/t-roomview.cpp. Anything else goes under build/m4e/.
    DO NOT EDIT: everything else, in particular src/sim/, src/session/, src/render/, tests/rooms/,
           tests/replays/, tests/gates/, llm-wiki/.
    GIT: read-only. PACKAGES: install nothing. WEB: read-only; post nothing.
    OTHER REPOS (Vulkan4AROS, aros-up, Opencode), ~/.claude/, ~/.agents/: read-only.

Don't ask for, infer, widen or grant any authorization yourself. If the work needs something
outside this block, stop that item and say so in the report.

## How to work

- **Edit early.** The last round read for 71 minutes and changed nothing. Do D249 first: it needs
  only the two `tools/room_parse` files. Read a file in parts, with grep and line ranges; never read
  `src/app/main.cpp`, the Makefile or a wiki page whole. Never read a file twice.
- Order: D249, D252, D251, D250, tests. Build after each. The session can end at any moment; what is
  on disk counts.
- Skills: use all relevant ones: `karpathy-guidelines`, and `karpathy-llm-wiki` to look something up.
  `aros-development` and `aros-architecture` only if you touch AROS code; this round should not.
- The wiki (`llm-wiki/wiki/index.md`), the Vulkan4AROS wiki
  (`~/Work/projects/Vulkan4Aros/llm-wiki/index.md`), its audit script (`scripts/aros_audit.sh`,
  read-only) and the internet are there if the facts below fall short. They should not.
- **Quick check, after each step:** `make -s -j8 linux tools tests && build/tools/kitty-lint src &&
  build/tests/t-roomview && build/tests/t-hub && build/tests/t-fuzz`
- Don't run the full gates (`tools/gates.sh`, `make test-ubsan`, `make replays`, `make aros`, the
  room check). They run by themselves on your patch after the session.
- Every file ends with a newline. No comment in `src/` has the word "new" or "delete" before a
  space (L7). No `static Type name;` in `src/` (L5).

## Facts (measured at cd57cea on a throw-away prototype: about 160 lines, all gates pass)

| Fact | Where |
|---|---|
| Room setup of `--room`: parse, layout, compile, load, quad bound, then the log | `run_engine`, main.cpp, from `// M3w D235: --room FILE` |
| `room_step` sets `room_done` on a win or a loss; then the World no longer steps | main.cpp |
| `room_reset` starts the same room again, logs `room_retry n=`; `session_restart(s, bin)` loads a room, keeps live play and treats keys that are down as spent | main.cpp, session.h |
| Key handling in room mode exists twice, with the same lines: in `run_frames` and `run_seconds`, around `room_retry(...)` | main.cpp |
| `room_retry` counts a held key once through `*down`; it must see the events while paused too | roomview.cpp, end |
| `render_frame`, hub branch: no `r_draw` and no `r_overlay`, so the frame is black, and an open menu is not drawn | main.cpp, about line 104 |
| `run_seconds` calls `hub_tick` once per loop pass, also when no tick is due, so residents run far too fast | main.cpp, `else if (a.in_hub)` before `pace_step` |
| `r_draw` draws the uploaded scene whatever its arguments, so the hub must cover the frame itself | render_frame.cpp |
| Test objects don't list the headers they include | Makefile |

## Design (D249 to D252: implement exactly; the gate reads these names and log lines)

**D249: the chapter file.** Text; `;` starts a comment, blank lines are skipped. `CHAPTER name` comes
first and once (the room parser's id rule, `parse_id`); then `ROOM path`, 1 to 32 times. In
`tools/room_parse.h`: `CHAPTER_MAX_ROOMS = 32`, `CHAPTER_PATH_LEN = 96`, `struct ChapterDef { char
name[24]; u32 count; char room[CHAPTER_MAX_ROOMS][CHAPTER_PATH_LEN]; }` and `bool
chapter_parse_file(const char* path, ChapterDef* out)`. It refuses with the parser's own `fail` line,
leaving `*out` alone: a file that can't be opened, a line longer than its buffer, a word without
exactly one value, an unknown word, a second CHAPTER, a ROOM before it, more than 32 rooms, a path of
96 characters or more, no rooms. Build it in a `static` or heap copy, not on the stack.
`data/chapters/ch1.chapter` names `ch1` and lists `tests/rooms/r01_corridor.room` to
`r12_mixed.room`, in number order.

**D252: headers rebuild the tests.** In the Makefile, after the t-fuzz rules, a rule without a recipe:
`build/tests/<t>.o` for every test in `$(TESTS)`, and `build/tests/obj/` `sim.o snapshot.o input.o
level.o session.o roomview.o`, depend on `TEST_HDRS := $(wildcard src/*/*.h src/platform/*/*.h
tools/*.h)`. Check: `make -n -W src/session/session.h build/tests/t-fuzz` lists `t-fuzz.o`.

**D251: the hub.** In `render_frame`'s hub branch, in this order: `r_begin`, `r_draw(r, s.dl, 1)`, one
`r_append_ui` (the menu frame while the menu is open, else the hub frame), `r_overlay` with `quads = 1`
as in the other branch, `r_present`. `hub_frame` starts with two rects: a backdrop 0,0 to 320,256 in
palette 0, then the plaza floor in palette 1, from cell 1,1 to the end of cell 10,7 of its grid (60,58
to 260,198). Both count in `nrect` and `nquad`. In `run_seconds`, `hub_tick` moves into the per-tick
loop: one step per tick, and none when no tick is due. In `run_frames` an open menu pauses it.

**D250: `--chapter FILE`.** With `--room`, `--tier-probe`, `--bench` or `--seq` it is a usage error
(rc 2); so is a missing value. Add it to the usage text.
1. `static const char* room_open(path, RoomSource&, RoomBin&, World& scratch)`: parse, layout, compile,
   quad bound (with `REQ_QUADS` for a room that has a requester). Returns 0 or the reason: `parse`,
   `size`, `quads`. `--room` uses it too, with the same `room_refused path= reason=` line and rc 2.
   The scratch World is the preview's (`es->ghost.w`), never one on the stack.
2. At the start: `chapter_refused path=` and rc 2 for a bad file. Then every room is opened once, so a
   bad one ends the run with `room_refused` and rc 2 before the window opens. Then the first room
   loads as with `--room`, and after the `room name=` line comes `chapter_room n=1 of=N name=...`.
3. `bool room_press(const PlatEvent* ev, u32 count, u8 plk, bool* down)` in roomview: `room_retry`'s
   rule for any key; `room_retry` calls it.
4. In a chapter, a fresh press of `PLK_FIRE` after the room is done and not paused: after a loss,
   `room_reset`; after a win, `room_next`: open the next room, `session_restart`, preview off,
   `room_done` false, `room_w`/`room_h` updated, log `chapter_room n=2 of=N name=...`. After the last
   room it logs `chapter_end name=... rooms=N` once, and nothing more happens. A fire that has been
   down since before the win counts for nothing. R works as before. Follow the key while paused too.
5. The ChapterDef lives in `EngineState`, not on the stack. Without `--chapter` nothing changes.

## Tests to write (`t-roomview`, which already links the parser)

- `chapter_parse_file`: ch1 gives 12 rooms, r01 first and r12 last, and each parses; a file with
  comments and blank lines; every refusal of D249, with `*out` untouched. Write the bad files under
  `build/tests/`.
- `room_press`: a press, a held key's repeats, a release and a second press, another key.
- `hub_frame` belongs to `t-hub`, which is outside this round: leave it out.

## Report (`build/m4e/report.md`, at most 40 lines)

1. What is done, per D number, and what is not.
2. Departures from this prompt, or "none".
3. Anything found in existing code that looks wrong: file and line; don't fix it.
4. Skills, wiki pages and web pages used, one line each.
