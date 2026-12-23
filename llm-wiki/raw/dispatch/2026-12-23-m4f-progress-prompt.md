# M4f dispatch prompt: a chapter remembers its won rooms

> Source: Docs/Development/dispatch/m4f_progress_opencode_prompt.md and m4f_progress_gates.sh (gitignored; the prompt below is the committed copy), dispatched in the Kitty Claude Code session
> Collected: 2026-12-23
> Published: 2026-12-23

The owner asked "dispatch the next most logical task to Opencode, same rules". Chapter play (M4e) starts at
the first room every time; the two-slot save of M3a and M3b was never called by the engine.

Chosen in the session, not by the owner: 12 flag bits per chapter, by the room's position in the chapter
file, so reordering a chapter's rooms later would mix up existing saves; a chapter whose rooms are all
won starts at its first room; the save root is `PROGDIR:` on AROS and the working folder on Linux.

## What the prototype found (4058581, about 70 lines)

- `CENSUS gates=10 pass=10 fails=0 blocked=0`, the round's own gate included. That gate fails on
  `main`, and on three broken copies (no resume, one chapter's flags for all, a write on every win).
- A newest slot cut short falls back to the other slot. A missing root fails the save and play goes on.

## Launch

`tools/h2/h2_dispatch_launch.sh --out build/m4f-run --ref 4058581 --model basalt/qwen4`, started
2026-12-23 at about 13:41, limit 3 hours.

## The prompt as dispatched

# opencode prompt: Kitty, **M4f** (a chapter remembers its won rooms) (2026-12-23)

## Owner authorization (read first; opencode never edits this block)

    PHASE: M4f (host only). --chapter always starts at the first room. The two-slot save
           (src/save/save.cpp, M3a/M3b) is built and tested, but the engine never calls it.
    BOOTS GRANTED: 0
    GPU: host lavapipe only: VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.json on every command
           that creates a Vulkan instance. Never the NVIDIA or the RADV driver.
    WRITE: ~/Work/Kitty/ at 4058581, only: tools/room_parse.h, tools/room_parse.cpp,
           src/app/main.cpp, tests/t-roomview.cpp, .gitignore (one line). Anything else goes under
           build/m4f/.
    DO NOT EDIT: everything else, in particular src/save/, src/include/, src/platform/, src/sim/,
           src/session/, data/, tests/gates/, Makefile, llm-wiki/.
    GIT: read-only. PACKAGES: install nothing. WEB: read-only; post nothing.
    OTHER REPOS (Vulkan4AROS, aros-up, Opencode), ~/.claude/, ~/.agents/: read-only.

Don't ask for, infer, widen or grant any authorization yourself. If the work needs something
outside this block, stop that item and say so in the report.

## How to work

- **Edit early.** Order: D253, its tests, D254. Build after each. Read files in parts, with grep and
  line ranges; never read `src/app/main.cpp` or a wiki page whole, and never a file twice. The
  session can end at any moment; what is on disk counts.
- Skills: use all relevant ones: `karpathy-guidelines`, and `karpathy-llm-wiki` to look something up.
  `aros-development` and `aros-architecture` only if you touch AROS code; the one AROS line here is
  a path string.
- The wiki (`llm-wiki/wiki/index.md`), the Vulkan4AROS wiki
  (`~/Work/projects/Vulkan4Aros/llm-wiki/index.md`), its audit script (`scripts/aros_audit.sh`,
  read-only) and the internet are there if the facts below fall short. They should not.
- **Quick check, after each step:** `make -s -j8 linux tools tests && build/tools/kitty-lint src &&
  build/tests/t-roomview && build/tests/t-save`
- Every manual run with `--chapter` gets `--save-root build/m4f/<dir>`, so no `Saves/` appears in the
  repository.
- Don't run the full gates (`tools/gates.sh`, `make test-ubsan`, `make replays`, `make aros`, the
  room check). They run by themselves on your patch after the session.
- Every file ends with a newline. No comment in `src/` has the word "new" or "delete" before a
  space (L7). No `static Type name;` in `src/` (L5).

## Facts (measured at 4058581 on a throw-away prototype: about 70 lines, all gates pass)

| Fact | Where |
|---|---|
| `Progress { u64 flags; u32 stripes, authors; }`; `sv_load(plat, root, &progress, &err)`, `sv_save(plat, root, progress)` | src/include/save.h |
| `sv_load` false with `err.line` 0: no save there (or not readable); above 0: the file `err.file` is malformed at that line | save.cpp |
| `sv_save` writes the older slot and makes `Saves/Kitty/v1` itself, but never the root: a missing root makes it return false | save.cpp |
| `save.o` is already linked into the engine | Makefile |
| `ChapterDef` and `chapter_parse_file` | tools/room_parse.{h,cpp}, end |
| `room_step` sets `room_done` on a win or a loss and is not called after that | main.cpp |
| The chapter's start: every room opened once, then room 0 opened again and loaded, then `chapter_room n=1` | main.cpp, from `// M4e D250: --chapter FILE` |
| `RunArgs` is zeroed with the EngineState; later code sets single fields only, so a field set at the chapter's start keeps its value | main.cpp |

## Design (D253, D254: implement exactly; the gate reads these names and log lines)

**D253: which flag is which room.** In `tools/room_parse.{h,cpp}`, pure functions:
- `int chapter_bit(const ChapterDef& c, u32 room)`: for the names `ch1` to `ch5`, exactly those, and
  rooms 0 to 11 that the chapter has: `(chapter - 1) * 12 + room`. Else -1: the room is played but
  not remembered. Bits 60 to 63 stay free for the story.
- `u32 chapter_resume(const ChapterDef& c, u64 flags)`: the first room whose flag is not set; 0 when
  a room before that has no flag bit, or when every room is won.

**D254: the engine saves and resumes.**
1. `--save-root DIR`, in the usage text. A missing value, or `--save-root` without `--chapter`, is a
   usage error (rc 2). The default root is `"PROGDIR:"` on AROS (`__AROS__`) and `"."` elsewhere, and
   `.gitignore` gets the line `/Saves/`.
2. At the chapter's start, after every room was opened once: `sv_load`. Log `progress_loaded
   flags=%016llx`, or `progress_refused file=%s line=%u` when `err.line` is above 0, or
   `progress_none`. A refusal is not fatal: the progress is then empty. The first room loaded is
   `chapter_resume(...)`, with `chapter_i` and the `chapter_room n=` line to match.
3. On the tick a room is won (in `room_step`), once: in a chapter, when `chapter_bit` gives a bit that
   is not set yet, set it and `sv_save`. Log `progress_saved flags=%016llx` or
   `progress_save_failed root=%s`. After a failure play goes on, and the flag stays set in memory, so
   the next win writes both. A bit that is already set writes nothing.
4. The `Progress` and the root live in `RunArgs`. `stripes` and `authors` are kept as loaded.
   `--room` and `--room-log` never load or save.

## Tests to write (`t-roomview`, which already links the parser)

- `chapter_bit`: ch1 room 0 is 0 and room 11 is 11; ch2 room 0 is 12; ch5 room 11 is 59; -1 for a room
  the chapter does not have, for room 12 of a longer chapter, and for the names `ch0`, `ch6`, `ch12`,
  `ch` and `t1`.
- `chapter_resume`: no flags gives 0; the first three won gives 3; a gap (0 and 2 won) gives 1; all won
  gives 0; another chapter's flags change nothing; a chapter without flags gives 0; a 13-room ch1 with
  the first twelve won gives 0.

## Report (`build/m4f/report.md`, at most 40 lines)

1. What is done, per D number, and what is not.
2. Departures from this prompt, or "none".
3. Anything found in existing code that looks wrong: file and line; don't fix it.
4. Skills, wiki pages and web pages used, one line each.
