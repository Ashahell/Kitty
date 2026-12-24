# M4l dispatch prompt: artwork for the flat rooms of Chapters 1 and 2

> Source: Docs/Development/dispatch/m4l_art_opencode_prompt.md and m4l_art_gates.sh (gitignored; the prompt below is the committed copy), dispatched in the Kitty Claude Code session
> Collected: 2026-12-24
> Published: 2026-12-24

The owner asked for the next most logical task. Sent to `basalt/qwen4` at pin 523719c. The first launch was refused
because the deployed guard skill was older than its source; it was relaunched once that was deployed again.

---

# opencode prompt: Kitty, **M4l** (artwork for the flat rooms of chapters 1 and 2) (2026-12-24)

## Owner authorization (read first; opencode never edits this block)

    PHASE: M4l (host only). The owner decided (D272): rooms are flat in chapters 1 and 2. They are still
           plain squares in one set of colours. This round draws them properly, in each era's colours:
           chapter 1 like Kickstart 1.3, chapter 2 like Workbench 2.
    BOOTS GRANTED: 0
    GPU: host lavapipe only: VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.json on every command
           that creates a Vulkan instance, and --headless on every run of build/linux/kitty.
    WRITE: ~/Work/Kitty/ at 523719c, only: src/roomart/roomart.h, src/roomart/sprites.h,
           src/roomart/roomart.cpp and tests/t-roomart.cpp (all new files), Makefile,
           src/render/render_internal.h, src/render/render_frame.cpp, src/render/render_init.cpp,
           src/app/main.cpp. Anything else goes under build/m4l/.
    DO NOT EDIT: everything else, in particular src/roomview/, src/roomiso/, src/hub/, src/ui/,
           data/, shaders/, tests/gates/, llm-wiki/.
    GIT: read-only. PACKAGES: install nothing. WEB: read-only; post nothing.
    OTHER REPOS (Vulkan4AROS, aros-up, Opencode, basalt), ~/.claude/, ~/.agents/: read-only.

Don't ask for, infer, widen or grant any authorization yourself. If the work needs something
outside this block, stop that item and say so in the report.

## How to work

- **Write early, in small steps.** Your FIRST two actions are to write `roomart.h` and `sprites.h` exactly as
  given below. Never plan more than the next step; one tool call per file or edit; build after each step.
- Order: 1. roomart.h; 2. sprites.h; 3. roomart.cpp; 4. the Makefile rules; 5. t-roomart.cpp;
  6. the renderer; 7. main.cpp. Steps 1 to 5 are a complete result by themselves.
- Read in parts, with grep and line ranges. Never read main.cpp, render_init.cpp or the Makefile whole.
- Skills: `karpathy-guidelines`, and `karpathy-llm-wiki` to look something up. `aros-development` and
  `aros-architecture` only if you touch AROS code; this round should not. The wiki
  (`llm-wiki/wiki/index.md`), the Vulkan4AROS wiki
  (`~/Work/projects/Vulkan4Aros/llm-wiki/index.md`), its audit script (`scripts/aros_audit.sh`,
  read-only) and the internet are there if the facts below fall short. They should not.
- **Quick check:** `make -s -j8 linux linux-debug tools tests && build/tools/kitty-lint src && build/tests/t-roomart`
- **See it work:** `VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.json build/linux/kitty --headless --frames 2
  --game --save-root build/m4l/s 2>&1 | grep -a "^era\|refused\|validation"` prints
  `era look=1 internal=320x256 view=flat`, no `refused`, and `validation_messages=0`.
- Don't run the full gates (`tools/gates.sh`, `make test-ubsan`, `make aros`). They run by themselves on
  your patch afterwards.
- Every file ends with a newline. No comment in `src/` has the word "new" or "delete" before a space (L7). No
  `static Type name;` without an initialiser in `src/` (L5; arrays are fine). Warnings are errors.

## Facts (measured at 523719c on a throw-away prototype; it passes all standard gates)

| Fact | Where |
|---|---|
| How the plain flat view reads the World (goal, gates, requesters, entities, clones, Kitty, border). Take the same loops and conditions. | `room_frame`, `draw_border` in src/roomview/roomview.cpp |
| `room_layout(w, h, &lay)`: cell size (at most 24) and corner in the 320 x 256 grid | src/roomview/roomview.h |
| `gate_open` | src/include/flowfield.h |
| `UiQuad` (corners, uv, pal), `UiFrame`, `UI_QUAD_MAX` 160 | src/ui/menu.h |
| The renderer's palette `r.pal[32][4]` is copied to the shader every frame. The menu, the hub, the plain rooms and the 3D rooms use entries 0 to 15 only; 16 to 31 are free | src/render/render_frame.cpp `update_ubo` |
| `LookPalette { n, rgb[32][3], ... }`, `pal_decode` | src/include/look.h |
| Era palettes `data/pal/ch1.kpal`, `ch2.kpal`; the rule `build/pal/%.palbin` exists. 24 red, 26 to 30 the clones' colours, 31 focus | Makefile, `PAL_BINS` |
| How a palette file is read: `pl_read_file` and `pal_decode((const u8*)b.data, (u32)b.n, &p)` | src/app/main.cpp, `o.palette` |
| `game_era` runs whenever a chapter or the hub starts; `a.iso_on` is already set there | src/app/main.cpp |

## Design (D275 to D278: implement exactly)

### D275: the module

`src/roomart/roomart.h`, verbatim:

```cpp
#pragma once
// roomart.h: M4l (D275, D276): the flat room with artwork, for the chapters before the 3D ones.
// Pure like roomview: it reads the World and fills an array of rects the caller owns.
#include "menu.h"
#include "sim_types.h"

constexpr u32 ART_QUADS_MAX = 3000;

struct ArtFrame {
    UiQuad* q;
    u32 cap;      // set by the caller, with q
    u32 n;
};

// The whole room in the colours of era 1 (Kickstart 1.3) or 2 (Workbench 2). False when the
// room cannot be shown, the era has no artwork, or something did not fit; never writes past cap.
bool art_room(const World& w, u32 w_, u32 h_, u32 era, bool recording, ArtFrame* out);
```

`src/roomart/sprites.h`, verbatim. Copy every row exactly, 12 rows of 12 letters each:

```cpp
#pragma once
// sprites.h: M4l (D275): the shapes of the flat rooms, 12 x 12 art pixels each, the same in
// every era. Letters: k outline, w light, m field, a accent, b accent's shade, c the figure's
// own colour, r the System's red, . nothing.

static const char* const k_kitty[12] = {
    ".wk.....wk..",
    ".wkk...wkk..",
    ".kkccccckk..",
    ".ccccccccck.",
    "cccccccccck.",
    "cckwwkkwwk..",
    "cckwkkkwkk.w",
    "cc.kkkkkk.wk",
    "cc..kwwk..wk",
    "...wkkkkk.kk",
    "...wkkkkkkk.",
    "...www.www..",
};
static const char* const k_nybble[12] = {
    "............",
    ".kkkk.......",
    "kwwwwk......",
    "kwrwrk.kkkk.",
    "kwwwwkkwwwwk",
    "kaaaakkwrwrk",
    ".k..k.kwwwwk",
    "......kaaaak",
    ".......k..k.",
    "............",
    "............",
    "............",
};
static const char* const k_block[12] = {
    "kkkkkkkkkkkk",
    "kwwwwwwwwwbk",
    "kwaaaaaaaabk",
    "kwabbbbbbabk",
    "kwabaaaababk",
    "kwabaaaababk",
    "kwabaaaababk",
    "kwabaaaababk",
    "kwabbbbbbabk",
    "kwaaaaaaaabk",
    "kbbbbbbbbbbk",
    "kkkkkkkkkkkk",
};
static const char* const k_goal[12] = {
    "kkkkkkkkkkkk",
    "kwwwwwwwwwwk",
    "kwkkkkkkkkwk",
    "kwkkkakkkkwk",
    "kwkkkaakkkwk",
    "kwkaaaaakkwk",
    "kwkaaaaaakwk",
    "kwkaaaaakkwk",
    "kwkkkaakkkwk",
    "kwkkkakkkkwk",
    "kwkkkkkkkkwk",
    "kwkkkkkkkkwk",
};
static const char* const k_sema[12] = {
    "kkkkkkkkkkkk",
    "kwwwwwwwwwwk",
    "kwkkkkkkkkwk",
    "kwkkrrrrkkwk",
    "kwkkrrrrkkwk",
    "kwkkkkkkkkwk",
    "kwkkmmmmkkwk",
    "kwkkmmmmkkwk",
    "kwkkkkkkkkwk",
    "kwwwwwwwwwwk",
    "kakakakakakk",
    "kkkkkkkkkkkk",
};
static const char* const k_mutex[12] = {
    "kkkkkkkkkkkk",
    "kwwwwwwwwwwk",
    "kwwwkkkkwwwk",
    "kwwkwwwwkwwk",
    "kwwkwwwwkwwk",
    "kwkkkkkkkkwk",
    "kwkaaaaaakwk",
    "kwkaakkaakwk",
    "kwkaakkaakwk",
    "kwkaaaaaakwk",
    "kwkkkkkkkkwk",
    "kkkkkkkkkkkk",
};
static const char* const k_ask[12] = {
    "kkkkkkkkkkkk",
    "kaaaaaaaaaak",
    "kkkkkkkkkkkk",
    "kwwwkkkkwwwk",
    "kwwkwwwkkwwk",
    "kwwwwwwkkwwk",
    "kwwwwwkkwwwk",
    "kwwwwkkwwwwk",
    "kwwwwwwwwwwk",
    "kwwwwkkwwwwk",
    "kwwwwwwwwwwk",
    "kkkkkkkkkkkk",
};
static const char* const k_join[12] = {
    "kkkkkkkkkkkk",
    "kwwwwwwwwwwk",
    "kwaawwwwaawk",
    "kwaawwwwaawk",
    "kwwaawwaawwk",
    "kwwwaaaawwwk",
    "kwwwwaawwwwk",
    "kwwwwaawwwwk",
    "kwwwwaawwwwk",
    "kwwwwaawwwwk",
    "kwwwwwwwwwwk",
    "kkkkkkkkkkkk",
};
static const char* const k_open[12] = {
    "kkkk....kkkk",
    "kcck....kcck",
    "kckk....kkck",
    "kkk......kkk",
    "............",
    "............",
    "............",
    "............",
    "kkk......kkk",
    "kckk....kkck",
    "kcck....kcck",
    "kkkk....kkkk",
};
```

### D276: what `art_room` draws (`src/roomart/roomart.cpp`)

**Colours** per era (entries of the renderer's palette):

| | floor | dot | wall | brick | lit | dark | k | w | m | a | b |
|---|---|---|---|---|---|---|---|---|---|---|---|
| era 1 | 16 | 18 | 17 | 16 | 17 | 18 | 18 | 17 | 16 | 19 | 18 |
| era 2 | 21 | 16 | 16 | 21 | 18 | 17 | 17 | 18 | 19 | 22 | 23 |

Letter `r` is 24; letter `c` is the colour given with the sprite ("own"); `.` draws nothing.

**Rects.** All in whole logical pixels. Art pixel n of a cell is at `(n * cell + 6) / 12` (integer) from the
cell's corner. `part(cell, x0, y0, x1, y1)` below means those art pixels, end not included. A rect without width
or height is left out. A sprite is drawn row by row, one rect for each run of the same letter. uv and pad are 0.
When `n` has reached `cap`, write nothing, remember it, and return false at the end.

First `out->n = 0`. Return false for an era other than 1 or 2, for a World with `WF_LOCKS` in `head.flags` (rooms
with pedestals are 3D ones), and when `room_layout` refuses. Then, in this order:

1. **Floor:** one rect over the whole room, colour floor. Then for each open cell, row by row (outside the room
   counts as open):
   - era 1: part 5,5,6,6 in dot; era 2: part 0,0,12,1 and part 0,1,1,12 in dot;
   - with a wall above it (y > 0): part 0,0,12,1 in dark;
   - with a wall to its left (x > 0): part 0,0,1,12 in dark.
2. **Walls:** for each wall cell, row by row: part 0,0,12,12 in wall, then
   - era 1, all in brick: 0,5,12,6; 0,11,12,12; 5,0,6,5; 11,6,12,11.
   - era 2: 0,0,12,1 and 0,1,1,12 in 20; 1,11,12,12 and 11,1,12,11 in 21. Then, only where the neighbour is not
     a wall: above 0,0,12,1 in lit; left 0,0,1,12 in lit; below 0,11,12,12 in dark; right 11,0,12,12 in dark.
3. **Goal** (`pad[0].kind == K_GOAL`): k_goal. **Gates** (`pos != 0`): semaphore k_sema (own 29), mutex k_mutex
   (own a), requester k_ask (own w), else k_join (own 30); when `gate_open`, k_open with the same own colour.
   **Requesters** (`id != 0`): k_ask, or k_open when `REQ_RESOLVED`, own w.
4. **Entities** (`kind != E_NONE`): patrol k_nybble, else k_block, corner at `ox + ((i64)e.x * cell >> 16)`, the
   same in y.
5. **Clones** (active, in slot order): k_kitty, own `26 + slot % 5`. Then **Kitty**: k_kitty, own a.
6. **Border**, as `draw_border`: won 29, else lost 24, else recording 28, else frozen 26, else none. Four rects,
   with x1, y1 the room's far corner: `ox-4, oy-4, x1+4, oy-1`; `ox-4, y1+1, x1+4, y1+4`; `ox-4, oy-1, ox-1, y1+1`;
   `x1+1, oy-1, x1+4, y1+1`.

Exact number of rects at tick 0, not recording:

| Room | era 1 | era 2 |
|---|---|---|
| r01_corridor | 217 | 259 |
| r02_detour | 300 | 382 |
| r03_block | 286 | 328 |
| r04_patrol | 376 | 473 |
| r05_two_patrols | 487 | 619 |
| r06_forbid | 377 | 484 |
| r07_sema | 249 | 291 |
| r08_sema_series | 305 | 357 |
| r09_mutex | 283 | 325 |
| r10_requester | 285 | 337 |
| r11_forbid_long | 407 | 530 |
| r12_mixed | 528 | 627 |
| r21_fork_intro | 406 | 505 |
| r22_fork_puzzle | 493 | 607 |
| r23_fork_timing | 477 | 607 |

### D275, the Makefile

`grep -n roomiso Makefile`: `roomart` gets the same rules, one for one, with
`INC_ROOMART := -Isrc/include -Isrc/ui -Isrc/roomview`: the four object rules (linux, linux-debug, aros,
aros-debug), `-Isrc/roomart` in `INC_APP` and `INC_APP_AROS`, `TESTS +=`, the test's three rules (its object also
depends on sprites.h), the `$(TEST_HDRS)` line, the `test` loop, and `test-ubsan` (the build and the run).
`t-roomart` links what `t-roomiso` links, with `roomart.o` for `roomiso.o`, **and `roomview.o`**; it compiles with
`-Isrc/roomart -Isrc/roomview`. `PAL_BINS` also gets `build/pal/ch1.palbin build/pal/ch2.palbin`.

### `tests/t-roomart.cpp`

In the style of `tests/t-roomiso.cpp` (`check`, how a room is loaded; `PASS t-roomart` or `FAIL t-roomart`, rc 0 or
1; no `HASH` lines). Write a helper that gives the colour on top at art pixel (ax, ay) of cell (x, y). It checks:

1. Every room of the table, both eras: true, the exact number, every rect in whole pixels, with a size, inside the
   room, colours 16 to 31 only, and in era 1 never 20 to 23.
2. r01_corridor: a few pixels of brick, seam, floor, dot, shadow, plate edge, exit arrow and Kitty in both eras.
3. Doors: r07_sema shut (`gate[0].count` 0: art pixel 5,3 is 24) and open (1: pixel 5,3 is floor, 1,1 is 29);
   r09_mutex and r21_fork_intro shut; r10_requester unresolved, then with `REQ_RESOLVED`.
4. r04_patrol: a patrol moved to x 3.5 is drawn half a cell on; the same entity as `E_BLOCK` is a crate.
5. r23_fork_timing, era 2, clones in slots 0 and 6 (`sim_clone_spawn`): hair colours 26 and 27.
6. The border: none; recording; frozen; recording before frozen; lost before recording; won before lost.
7. Refused, with n 0: era 0, era 3, r24_lock. `cap` exactly the needed number passes; `cap` 100 gives false, n 100,
   and a marker in `q[100]` is untouched.

### D277: the renderer

1. `render_internal.h`: forward-declare `struct UiQuad;` beside `struct UiFrame;`. After `r_append_ui`:

```cpp
// M4l D277: the same for any number of quads, rects first. r_append_ui is this with a UiFrame.
bool r_append_quads(RendCtx&, const UiQuad* q, u32 nrect, u32 nquad);
// M4l D277: the era's colours for the flat rooms, from the next frame on: entries 16..23 are the
// first eight of p, 24..31 the System's own. Entries 0..15 stay.
void r_set_era(RendCtx&, const LookPalette& p);
```

2. `render_frame.cpp`: today's `r_append_ui` body becomes `r_append_quads`, with `quads[k]` for `f.quads[k]` and
   `nquad > r.vcap / 4u` for `nquad > UI_QUAD_MAX`. `r_append_ui` returns false when `f.nquad > UI_QUAD_MAX`, else
   calls it.
3. `render_init.cpp`: `r_set_era`: for i from 16 to 31, `r.pal[i]` is `p.rgb[i < 24 ? i - 16 : i]` over 255, alpha 1.

### D278: the game (`src/app/main.cpp`)

1. `#include "roomart.h"`; beside `g_iso_i`: `static UiQuad g_art_q[ART_QUADS_MAX + UI_QUAD_MAX];`; in `RunArgs`:
   `u32 flat_era;` (0 without artwork).
2. Before `game_era`, `static void flat_art(RunArgs& a, u32 era)`: return when `a.flat_era == era`; set it to 0; return
   when era is 0; read `build/pal/ch%u.palbin`; when that fails log `palette_refused path=%s` and return (the room
   stays the plain one); else `r_set_era(*a.r, p)` and `a.flat_era = era`.
3. In `game_era`, right after `a.iso_on` and `level` are known and **before** the early return:
   `flat_art(a, a.in_hub || a.iso_on ? 0u : n);`
4. `render_room` gets a last parameter `u32 era`; `render_play` passes `a.flat_era`. In the drawing chain, between
   the `iso` branch and the `room_frame` branch: `else if (era && art_room(view, w, h, era, session_recording(sess),
   &af))`, with `ArtFrame af = { g_art_q, ART_QUADS_MAX, 0 };` declared beside `uf`. In it: empty `uf`, add the
   requester or the hint exactly as the other branches do, copy `uf`'s quads behind the `af.n` rects, and
   `r_append_quads(r, af.q, af.n + uf.nrect, af.n + uf.nquad)`.

The menu, the hub, 3D rooms, `--iso`, `--room` and `--chapter` don't change by one pixel.

## What the round's own gate does afterwards

It compares six rooms, played as the first room of chapter 1 or 2, with the prototype's pictures: every pixel must be
the same. The menu, the hub, chapter 3, `--iso`, `--room` and a game without the palettes must be the same as before
the round. The Vulkan validation layer is on. It links your t-roomart against the prototype's module (it must pass)
and against six broken copies: doors that never open, clones in one colour, one rect past the capacity, lost before
won, a room with pedestals not refused, a requester that never changes. Your test must fail on each.

## Report (`build/m4l/report.md`, at most 25 lines)

1. What is done, per D number, and what is not.
2. Departures from this prompt, or "none".
3. The output of the quick check and of "see it work".
4. Skills, wiki pages and web pages used, one line each.
