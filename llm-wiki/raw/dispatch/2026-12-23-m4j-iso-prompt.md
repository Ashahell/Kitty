# M4j dispatch prompt: the rooms in isometric 3D, behind --iso

> Source: Docs/Development/dispatch/m4j_iso_opencode_prompt.md and m4j_iso_gates.sh (gitignored; the prompt below is the committed copy), dispatched in the Kitty Claude Code session
> Collected: 2026-12-23
> Published: 2026-12-23

The owner asked "dispatch the next most logical task to Opencode, same rules". The GDD asks for a fixed
isometric camera, and the rooms were still flat squares, so the look levels had little to show. Sent to
`basalt/qwen4` at pin ffb0cf7.

Chosen in the session, not by the owner: 3D stays behind the option `--iso` until the owner has judged it
(the right arrow moves Kitty down and right on the screen); the walls' heights; the round is one pure module
and its test plus seven small edits, because M4i was too large for this model and came back empty.

The prototype (build/m4j-prep/proto.patch, gitignored) passes the nine standard gates, and its rooms draw in
all four looks. The placeholder Kitty's own shading makes her top faces the darkest; that is the old mesh,
not this round.

---

# opencode prompt: Kitty, **M4j** (the rooms in isometric 3D, behind `--iso`) (2026-12-23)

## Owner authorization (read first; opencode never edits this block)

    PHASE: M4j (host only). The GDD asks for a fixed isometric camera; rooms are still flat squares.
           This round builds the 3D room as a pure module and shows it with the option --iso.
           Without --iso nothing changes.
    BOOTS GRANTED: 0
    GPU: host lavapipe only: VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.json on every command
           that creates a Vulkan instance, and --headless on every run of build/linux/kitty.
    WRITE: ~/Work/Kitty/ at ffb0cf7, only: src/roomiso/roomiso.h, src/roomiso/roomiso.cpp and
           tests/t-roomiso.cpp (all new files), Makefile, src/app/main.cpp. Anything else goes under
           build/m4j/.
    DO NOT EDIT: everything else, in particular src/render/, src/roomview/, src/sim/, shaders/,
           tests/gates/, llm-wiki/.
    GIT: read-only. PACKAGES: install nothing. WEB: read-only; post nothing.
    OTHER REPOS (Vulkan4AROS, aros-up, Opencode, basalt), ~/.claude/, ~/.agents/: read-only.

Don't ask for, infer, widen or grant any authorization yourself. If the work needs something
outside this block, stop that item and say so in the report.

## How to work

- **Write files early and in small pieces.** The last round read for 7 minutes, planned the whole
  change in one answer, hit its output limit and saved nothing. Your FIRST action is to write
  `src/roomiso/roomiso.h` exactly as given below. Never plan more than the next step; one tool call
  per file or edit; build after each step. What is on disk counts.
- Order: 1. roomiso.h; 2. roomiso.cpp; 3. the Makefile rules; 4. t-roomiso.cpp; 5. main.cpp.
  Steps 1 to 4 are a complete result by themselves.
- Read in parts, with grep and line ranges. Never read `src/app/main.cpp` or the Makefile whole.
- Skills: `karpathy-guidelines`, and `karpathy-llm-wiki` to look something up. `aros-development` and
  `aros-architecture` only if you touch AROS code; this round should not. The wiki
  (`llm-wiki/wiki/index.md`), the Vulkan4AROS wiki
  (`~/Work/projects/Vulkan4Aros/llm-wiki/index.md`), its audit script (`scripts/aros_audit.sh`,
  read-only) and the internet are there if the facts below fall short. They should not.
- **Quick check:** `make -s -j8 linux tools tests && build/tools/kitty-lint src && build/tests/t-roomiso`
- Don't run the full gates (`tools/gates.sh`, `make test-ubsan`, `make aros`, the room check). They
  run by themselves on your patch afterwards.
- Every file ends with a newline. No comment in `src/` has the word "new" or "delete" before a space
  (L7). No `static Type name;` without an initialiser in `src/` (L5; arrays are fine). Warnings are
  errors.

## Facts (measured at ffb0cf7 on a throw-away prototype; it passes all standard gates)

| Fact | Where |
|---|---|
| What a room holds, and how the flat view reads it (goal, gates, pedestals, requesters, entities, clones, Kitty, wait lines, border) | `room_frame`, `draw_waits`, `draw_border` in src/roomview/roomview.cpp. Take the same loops and conditions. |
| `sim_wall_at`, `lock_waits`, `lock_deadlock`, `sim_clone_spawn` | src/include/sim_types.h |
| `gate_open` | src/include/flowfield.h (include it in roomiso.cpp) |
| `AsMesh`, `AsVert` (Kitty's mesh; id 1) | src/include/assets.h |
| `UiFrame`, `UiQuad` | src/ui/menu.h |
| The camera is fixed: it looks at world (8, 5), +x goes right and down on the screen, +y left and down, +z up. One unit is 11.4 by 5.7 pixels. **The renderer is not changed; the room is moved and scaled to fit.** | src/render/render_util.cpp |
| The renderer has a depth buffer and drops faces that turn away, so no sorting is needed, but the corner order matters: use the index order given below. | |
| `RVert` and `RDraw`, the renderer's types | src/render/render_internal.h (main.cpp already sees them) |

## Design (D268 to D271: implement exactly)

**D268: the module.** `src/roomiso/roomiso.h`, verbatim:

```cpp
#pragma once
// roomiso.h: M4j (D268 to D270): the room in isometric 3D, as the GDD's camera asks.
// Pure like roomview: it reads the World and fills vertex and index arrays the caller owns.
#include "assets.h"
#include "menu.h"
#include "sim_types.h"

// One vertex and one draw, in the shape the renderer's RVert and RDraw have.
struct IsoVert { float p[3]; float q[3]; u8 c[4]; float uv[2]; };
struct IsoDraw { u32 first, count; float w; };   // indices, and the key blend of the mesh

constexpr u32 ISO_DRAWS_MAX = 1 + 1 + MAX_CLONES;    // the room, Kitty, the clones

struct IsoScene {
    IsoVert* v; u16* ix;
    u32 capv, capi;                  // set by the caller, with v and ix
    u32 nv, ni, ndraw;
    IsoDraw draw[ISO_DRAWS_MAX];
    float scale, ox, oy;             // room cell (x, y) is at world (ox + x*scale, oy + y*scale)
};

// Scale and origin for a room of w x h cells; false (s untouched) when it cannot be shown.
bool iso_place(u32 w, u32 h, IsoScene* s);
// The whole room. False when the room cannot be shown or something did not fit in the arrays;
// never writes past capv or capi. `cat` may be 0.
bool iso_room(const World& w, u32 w_, u32 h_, const AsMesh* cat, u32 tick, IsoScene* s);
// The state border around the screen; an empty frame when there is none.
void iso_border(const World& w, bool recording, UiFrame* out);
```

- `iso_place`: false when w or h is 0, w > GRID_W, h > GRID_H, or w + h > 52.
  `scale = min(26 / (w + h), 1.75)`, `ox = 8 - w * scale / 2`, `oy = 5 - h * scale / 2` (floats).
- **Vertex:** a room point (x, y, z), in cells, becomes `p = (ox + x*scale, oy + y*scale, z*scale)`;
  `q` is the same point except for the mesh; `c = { palette, shade, 0, 0 }`; uv 0.
- **Face:** 4 vertices and 6 indices in the order `0, 2, 1, 0, 3, 2`.
  Before every face or mesh: if its vertices or indices do not fit in capv or capi, or the vertices
  pass 65535, write nothing, remember it, and `iso_room` returns false.
- **Top** (x0, y0, x1, y1, z): corners `(x0,y0) (x1,y0) (x1,y1) (x0,y1)` at height z.
- **Box** (x0, y0, x1, y1, z0, z1): only the three faces the camera sees: the top at z1, shade 235; the
  +x side, corners `(x1,y0,z0) (x1,y1,z0) (x1,y1,z1) (x1,y0,z1)`, shade 150; the +y side, corners
  `(x1,y1,z0) (x0,y1,z0) (x0,y1,z1) (x1,y1,z1)`, shade 195.
- **Block** n/8 on cell (x, y): a box from `x + 0.5 - n/16` to `x + 0.5 + n/16`, the same in y.

**D269: what `iso_room` draws.** `nv = ni = ndraw = 0`, `iso_place`, then, row by row and in this order:

| Thing | Drawn as | Palette |
|---|---|---|
| Floor cell | a top at z 0, shade 255 when x + y is odd, else 215 | 0 |
| Wall cell | a box over the whole cell from 0 to its height: 1.0 in column 0 or row 0; else 0.2 in the last column or row; else 0.4 | 1 |
| Goal | block 6/8, 0 to 0.08 | 6 |
| Gate (`pos != 0`) | block 8/8, 0 to 0.7, or to 0.05 while `gate_open` | semaphore 10, mutex 9, requester 11, forkjoin 8 |
| Pedestal | block 8/8, 0 to 0.12; on it block 6/8, 0.12 to 0.16 | 9; on it: free 0, Kitty's 7, a clone's 5 |
| Requester (`id != 0`) | block 4/8, 0 to 0.6; resolved: 0 to 0.05 | 11; resolved 3 |
| Entity | block 6/8, 0 to 0.6, at `e.x / 65536.0f`, `e.y / 65536.0f` | patrol 14, else 2 |
| Wait lines, only with `WF_LOCKS` | as `draw_waits`, between cell centres: a box along x at the waiter's y, then one along y at the holder's x, each 0.06 wider on every side, z 1.0 to 1.08; left out when that distance is 0 | 13, all 14 when `lock_deadlock` |

All of that is **draw 0** (`w` 0). Then one draw for each active clone (palette 5, at `cur_x, cur_y`), in
slot order, and last Kitty (palette 7, at `cell_x, cell_y`), each with `w = (tick % 48) / 48.0f`:

- with a mesh: every vertex of `cat`, `p` and `q` each moved by (x + 0.5, y + 0.5, -0.25) in cells before
  the scale; palette `pal + pal_off`, shade from the vertex; the mesh's own indices plus the base;
- without one: block 4/8, 0 to 0.8.

`iso_border`: `nrect = nquad = 0`; the colour by `draw_border`'s rule (won 6, else lost 14, else recording 5,
else frozen 11, else return). Four rects (x0, y0, x1, y1): `2,2,318,5`; `2,251,318,254`; `2,5,5,251`;
`315,5,318,251`; uv and pad 0, `nrect` = `nquad` = 4.

Expected at tick 0 with `cat` 0 and room enough:

| Room | nv | ni | ndraw | scale | ox | oy |
|---|---|---|---|---|---|---|
| r01_corridor (8x3) | 264 | 396 | 2 | 1.7500 | 1.0000 | 2.3750 |
| r12_mixed (12x5) | 624 | 936 | 2 | 1.5294 | -1.1765 | 1.1765 |
| r22_fork_puzzle (14x5) | 680 | 1020 | 2 | 1.3684 | -1.5789 | 1.5789 |
| r25_two_locks (10x3) | 392 | 588 | 2 | 1.7500 | -0.7500 | 2.3750 |

**D270: `--iso` in `src/app/main.cpp`.** Seven small edits; copy how `--game` is done (`grep -n '"--game"\|o.game'`):

1. `#include "roomiso.h"`; an option flag `iso`; `--iso` parsed beside `--game`; in the usage text; refused
   (usage, rc 2) without `--room`, `--chapter` or `--game`.
2. File-level arrays `static IsoVert g_iso_v[12000]; static u16 g_iso_i[36000];`, and a `static_assert` that
   `sizeof(IsoVert) == sizeof(RVert)`.
3. `RunArgs` gets `IsoScene* iso;` (0 without `--iso`), set where `ra.ghost` is set, from an `IsoScene` in
   `run_engine` with the arrays and capv 12000, capi 36000.
4. Where room mode makes the empty scene (`std::memset(&scene, 0`): `scene.verts = (RVert*)g_iso_v;
   scene.idx = g_iso_i;`, after `r_set_scene`.
5. `render_room` takes `RScene&` (no const) and an `IsoScene* is`. Move `ghost_update` and `view` up,
   before `r_begin`. Then `bool iso = is && !hub && !(menu && menu->open) && iso_room(view, w, h,
   as_get(as_instance(), 1), tick, is);`, and copy nv, ni, ndraw and the draws into `scene` (alpha 1, pipe
   0, the rest 0), or set the three counts to 0 when `iso` is false.
6. In the drawing chain, before the `room_frame` branch: `else if (iso)`: `iso_border`, then the requester
   or the hint exactly as the flat branch adds them, and `r_append_ui` only when the frame has a quad.
7. Pass `a.iso` in the one call of `render_room`.

**D271: the Makefile and the test.** `grep -n roomview Makefile`: `roomiso` gets the same rules, one for one:
the four object rules (linux, linux-debug, aros, aros-debug; same flags, `$(INC_ROOMVIEW)`),
`-Isrc/roomiso` in `INC_APP` and `INC_APP_AROS`, `TESTS +=`, the test's three rules, `TEST_HDRS`' list, the
`test` loop, and `test-ubsan` (both the build and the run). `t-roomiso` links `roomiso.o` and what
`t-roomview` links.

`tests/t-roomiso.cpp`, in the style of `tests/t-roomview.cpp` (`check`, a table of the 22 rooms, how a room is
loaded; `PASS t-roomiso` or `FAIL t-roomiso`, rc 0 or 1). No `HASH` lines. It checks:

1. `iso_place`: 8x3, 14x5 and 16x5 by value (within 0.0001); refused: 0x5, 5x0, 129x5, 30x30.
2. The four rows of the table above, with exact nv, ni and ndraw.
3. Every room of the table: true; every index < nv; `ni % 3 == 0`; the draws cover 0 to ni without a gap.
4. **Corner order:** for every triangle of draw 0 the cross product `n = (b - a) x (c - a)` has
   `n.x + n.y + n.z < 0`. (The camera's own order: with the indices above every triangle comes out negative.)
5. **The room is in the middle:** over all vertices of draw 0 of r01_corridor, min x + max x is 16 and
   min y + max y is 10 (within 0.001).
6. A gate that opens gets lower: r07_sema with `gate[0].count` set to 0 (closed), then to 1 (open);
   compare the highest z of the vertices with palette 10 (0.7 and 0.05 times the scale).
7. **Clones:** r23_fork_timing with clones in slots 0 and 1 (`sim_clone_spawn`): two more draws, and both have
   vertices with palette 5.
8. **Too small:** arrays of 12000 and 36000, but capv set to 101, then capi to 101: false both times, nv <=
   capv, ni <= capi, and a marker value in `v[101]` and `ix[101]` is untouched.
9. A mesh of three vertices as `cat`: Kitty's draw has 3 indices, its palette is 7 + pal_off, `w` is 0.5 at
   tick 24, and p and q differ as the mesh's do, times the scale.
10. `iso_border`: 0 quads for a plain World; 4 rects of the right palette when won, lost, recording, frozen;
    won before lost.

## What the round's own gate does afterwards

It draws six rooms with `--iso` during their recorded solutions and compares them with the prototype's
pictures (at most 1 % of the pixels may differ), checks that `--iso` alone is refused, and links your
t-roomiso against the prototype's module (it must pass) and against five broken copies: turned corners, a
gate that never gets lower, no check on capv, a room off the middle, only the first clone drawn. Your test
must fail on each of those five.

## Report (`build/m4j/report.md`, at most 30 lines)

1. What is done, per D number, and what is not.
2. Departures from this prompt, or "none".
3. The output of the quick check.
4. Skills, wiki pages and web pages used, one line each.
