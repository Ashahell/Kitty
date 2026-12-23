# M4k dispatch prompt: the game changes look and view with the chapter

> Source: Docs/Development/dispatch/m4k_era_opencode_prompt.md and m4k_era_gates.sh (gitignored; the prompt below is the committed copy), dispatched in the Kitty Claude Code session
> Collected: 2026-12-24
> Published: 2026-12-23

The owner replied "Dispatch it" to the per-chapter switch that follows from D272. Sent to `basalt/qwen4` at pin
b4a8088.

Chosen in the session, not by the owner: the hub stays flat for now and takes the look of the last chapter
finished, as GDD v3 says; the era palettes are not switched yet, because the flat rooms use colour slots the
era palettes leave black, so that waits for the flat artwork.

The prototype (build/m4k-prep/proto.patch, gitignored) passes the nine standard gates and the round's own gate.
That gate caught four broken copies: an object left over after a change of look, no lit shader for look 4, 3D
one chapter late, and the menu picture not read again. The engine's own `validation_messages=` line is logged
before the renderer shuts down, so it never shows leaked Vulkan objects; the gate reads the validation layer's
own log instead.

---

# opencode prompt: Kitty, **M4k** (the game changes look and view with the chapter) (2026-12-23)

## Owner authorization (read first; opencode never edits this block)

    PHASE: M4k (host only). The owner decided (D272): rooms are flat in chapters 1 and 2, isometric 3D
           from chapter 3. The GDD gives chapter n look level n. Today the whole game runs in one look
           and flat. This round makes the game (--game) switch both when a chapter starts.
    BOOTS GRANTED: 0
    GPU: host lavapipe only: VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.json on every command
           that creates a Vulkan instance, and --headless on every run of build/linux/kitty.
    WRITE: ~/Work/Kitty/ at b4a8088, only: src/render/render_init.cpp, src/render/render_internal.h,
           src/app/main.cpp. Anything else goes under build/m4k/.
    DO NOT EDIT: everything else, in particular the Makefile, src/roomiso/, src/hub/, src/look/,
           shaders/, data/, tests/, llm-wiki/.
    GIT: read-only. PACKAGES: install nothing. WEB: read-only; post nothing.
    OTHER REPOS (Vulkan4AROS, aros-up, Opencode, basalt), ~/.claude/, ~/.agents/: read-only.

Don't ask for, infer, widen or grant any authorization yourself. If the work needs something
outside this block, stop that item and say so in the report.

## How to work

- **Write early, in small edits.** Never plan more than the next step; one tool call per edit; build
  after each step. What is on disk counts.
- Order: 1. `make_target` (a pure move, build); 2. `r_relook` (build); 3. main.cpp (build after each edit).
- Read in parts, with grep and line ranges. Never read main.cpp or render_init.cpp whole.
- Skills: `karpathy-guidelines`, and `karpathy-llm-wiki` to look something up. `aros-development` and
  `aros-architecture` only if you touch AROS code; this round should not. The wiki
  (`llm-wiki/wiki/index.md`), the Vulkan4AROS wiki
  (`~/Work/projects/Vulkan4Aros/llm-wiki/index.md`), its audit script (`scripts/aros_audit.sh`,
  read-only) and the internet are there if the facts below fall short. They should not.
- **Quick check:** `make -s -j8 linux linux-debug tools && build/tools/kitty-lint src`
- **See it work** (a fresh game, one frame):
  `VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.json build/linux/kitty --headless --frames 2 --game --save-root build/m4k/s | grep -a "^era\|refused"`
  must print `era look=1 internal=320x256 view=flat`.
- Don't run the full gates (`tools/gates.sh`, `make test-ubsan`, `make aros`). They run by themselves on
  your patch afterwards.
- No comment in `src/` has the word "new" or "delete" before a space (L7). Warnings are errors.

## Facts (measured at b4a8088 on a throw-away prototype; it passes all standard gates)

| Fact | Where |
|---|---|
| Only these things have the look target's size: the internal image and its view, the depth buffer and its view, the render pass with its framebuffer, the readback buffer, the pipelines (their viewport) | `setup_resources` in src/render/render_init.cpp |
| Everything else (window, swapchain, scene buffers, textures, font, splash image, descriptors, fence) stays when the look changes; the blit reads `r.look` each frame | same file, render_frame.cpp |
| How each object is destroyed | `r_shutdown` in the same file; `rv_destroy_image` and `rv_destroy_buffer` also set the handles to 0 |
| `RenderLook` is 4 u32 and 5 u8 with padding: never `memcmp` it | src/include/look.h |
| `look_for_chapter(1..4)` = 1..4; `look_for_hub(n)` for n finished chapters: 0 and 1 give 1, 2 gives 2, 3 gives 3, 4 gives 4 | src/look/look.cpp |
| `load_look_file(plat, path, settings, &LookLoad)` reads a `.lookbin`; the files are `build/look/l1.lookbin` to `l4.lookbin` and already built by `make linux` | src/app/main.cpp |
| `a.chaps` is set only in the game; `a.chapter` points into it; `a.hub_game.ch[i].won/.rooms` are filled by `hub_fill`, which `hub_enter` calls | src/app/main.cpp |
| `room_goto`, `hub_enter` and the menu's actions all run between two frames | src/app/main.cpp |

## Design (D273, D274: implement exactly)

### D273: change the look of a running renderer (`src/render/`)

1. **A pure move.** Above `setup_resources` add `static void make_target(RendCtx& r)`. Move into it, from
   `setup_resources`: the internal image (`rv_image` of `img`), the depth image, `VkImageViewCreateInfo vi`
   with both `CreateImageView` calls, `create_render_pass(...)`, and the `rv_buffer` of `rbuf` with its
   `MapMemory` into `rmap`. In `setup_resources` the place of the images becomes `make_target(*r);`. The rest
   of `setup_resources` still uses a `vi` for the checker texture and the font: declare it there again, with
   sType, viewType 2D, levelCount 1 and layerCount 1. Build. Nothing may look different.
2. In `render_internal.h`, after `r_look`:

```cpp
// M4k D273: change the look of a running renderer, between two frames. The window, the
// swapchain, the scene and the textures stay. False, and nothing changed, when the target
// is out of range; true at once when it is the look in force.
bool r_relook(RendCtx&, const RenderLook&);
```

3. `r_relook` in `render_init.cpp`, before `r_shutdown`:
   - false when `!look_range_ok(lk)`; true when all nine fields equal `r.look`'s;
   - `DeviceWaitIdle` (through `rv_chk`, as `r_shutdown` does);
   - destroy, and set each handle to 0: the ten `pip[]`, `fb`, `rp`, `img_view`, `depth_view`; then
     `rv_destroy_image` for `img` and `depth`, `rv_destroy_buffer` for `rbuf`; `r.rmap = 0`, `r.cur_pipe = 0`;
   - `r.look = lk; g_look = lk; make_target(r);`
   - when `lk.lit` and there is no `r.fs[4]` yet, load `"FS_lit"` into it (it is kept when the look goes back);
   - `rv_create_pipelines(r, lk.w, lk.h); return true;`

### D274: the game's look and view (`src/app/main.cpp`)

1. `RunArgs`, after `iso`: `bool iso_on;` (the room is drawn in 3D now) and `bool iso_force, look_fixed;`
   (`--iso` and `--look`). Where `ra.iso` is set: `ra.iso = &iso_scene;` always, `ra.iso_on = ra.iso_force =
   o.iso;` and `ra.look_fixed = o.look != 0;`. In `render_play`, the last argument becomes
   `a.iso_on ? a.iso : 0`.
2. `ra.menu_level`: with `--look` the profile's level as now; else 0 in the game (`o.game`), 1 otherwise.
3. After `load_look_file`, with a forward declaration beside `menu_art`'s:

```cpp
// M4k D274: the look and the view of the story's time. Chapter n has look n, and 3D rooms
// from chapter 3 on (D272); the hub has the look of the last chapter finished, and stays
// flat. Only the game does this. A profile that cannot be read leaves the look as it is.
static void game_era(RunArgs& a) {
    if (!a.chaps) return;
    u32 n = 0;
    if (a.in_hub) while (n < a.chap_n && a.hub_game.ch[n].won == a.hub_game.ch[n].rooms) n++;
    else n = (u32)(a.chapter - a.chaps) + 1;
    a.iso_on = !a.in_hub && (a.iso_force || n >= 3);
    u32 level = a.in_hub ? look_for_hub(n) : look_for_chapter(n);
    if (a.look_fixed || level == a.menu_level) return;
    ...
}
```

   The rest, in this order: `a.menu_level = level;` `a.art_tried = false; a.art = false;` (the menu reads its
   picture again); the path `build/look/l%u.lookbin` with `rt_fmt`; `load_look_file` with `*a.set`, then
   `r_relook(*a.r, l.lk)`; when either is false log `look_refused path=%s` and return; else log
   `era look=%u internal=%ux%u view=%s` with `3d` or `flat`.
4. Call `game_era(a);` in three places: at the end of `hub_enter`, after its log line; in `room_goto`, after
   the `chapter_room` line and before `hint_start`; and in `run_engine`, as the `else` of
   `if (ra.chaps && ra.progress.flags) hub_enter(ra);`.

`--room`, `--chapter` and a run without the game change nothing: no `era` line, the same pictures.

## What the round's own gate does afterwards

It plays a small game through chapters 3 and 4 and starts it over, with the menu opened after each change, and
compares the log lines; checks `--look`, `--iso` and a missing profile; compares the hub after 1 to 4 chapters
with the same look given by `--look`, byte for byte; looks at the first room of each chapter; and reads the
Vulkan validation layer's own log, which also lists every object not destroyed.

## Report (`build/m4k/report.md`, at most 25 lines)

1. What is done, per D number, and what is not.
2. Departures from this prompt, or "none".
3. The output of the quick check and of "see it work".
4. Skills, wiki pages and web pages used, one line each.
