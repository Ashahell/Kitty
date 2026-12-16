# M3i dispatch prompt: the L4 key light, the first true-colour pipeline set (art bible E3)

> Source: Docs/Development/dispatch/m3i_l4_key_light_opencode_prompt.md (gitignored; this is the committed copy), dispatched in the Claude Code session
> Collected: 2026-12-16
> Published: 2026-12-16

On 2026-12-16 the owner asked to "dispatch the next most logical task to Opencode, same rules".
After M3h every level still drew with the same five pipelines and the baked per-face shade, so an
L4 frame was byte-identical to an L3 frame (both 640x512). M3i was chosen as the next E3 step: a
sixth shader, FS_lit, lighting the flat and no-cull draws per pixel with a fixed top-left key light
over an ambient term, in linear light with exact sRGB conversions, the face normal worked out from
the world position in the shader; two lit pipelines created at startup only for an L4 profile;
every other level and every frame without `--look l4` unchanged.

Launch: tools/h2/h2_dispatch_launch.sh with --out build/m3i-run, model
nvidia/stepfun-ai/step-5-preview, ref 998f1b673345aeb7d5fb8ab73634a27406d25a03, harvest
build/m3i. Baselines measured before the dispatch at `998f1b6` (code identical to `f104a13`):
headless lavapipe (`VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.json`, 300 frames, dumps 0,
150, 299), all `validation_messages=0` and `shaders=5 pipelines=5`: default and L1
`878c26097f01fc0c 43998564db836431 1934b465645ac710`; L2
`065f3cd24f9a2a2f 8608a5863ea0ab71 518750d00e29423f`; L3 and L4
`72fe0b5591da7515 9aa1315f47d42c19 ec06216575e53654`. The Vulkan4AROS audit at `9005c5a5`:
`Audit complete: 0 error(s), 0 warning(s)`.

The prompt as dispatched:

# opencode prompt — Kitty: Core Awakening, **M3i** (host only: the L4 key light, the first true-colour pipeline set, art bible E3) (2026-12-16)

## Owner authorization (read first — opencode never edits this block)

    PHASE: M3i (host only). The owner asked on 2026-12-16 for "the next most logical task". M3g
           (ff474e6) made the renderer draw at a look profile's internal size; M3h (f104a13) widened
           the palette uniform to 32 entries. Every level still draws with the same five pipelines
           and the same baked per-face shade, so an L4 frame is byte-identical to an L3 frame
           (both 640x512). Art bible §2.1 gives L4 "per-pixel: 1 key light + ≤ 4 point lights" and
           "true colour (RGBA8, sRGB)"; §11 E3 asks for "pipeline sets per level, created at
           startup or chapter load, never inside a room" and an L4 test room measured on lavapipe.
           M3i adds the first L4 pipeline set: a sixth shader, FS_lit, that lights the flat and
           no-cull draws per pixel with the top-left key light (LIGHTS base = 1 on lavapipe),
           created at startup only when the profile is L4. Every other level, and every frame
           without --look l4, stays byte-identical.
    BOOTS GRANTED: 0
    LANE: none. Nothing in this round starts an AROS guest, writes to ~/Work/lanes/, or talks to a
           spike server.
    GPU: host lavapipe only, always selected with
           VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.json on every command that creates a
           Vulkan instance. Never run anything on the NVIDIA or the AMD (RADV) driver; never
           unset or widen VK_DRIVER_FILES. If lavapipe can't run in the sandbox, the render gates
           are BLOCKED (never PASS) and the rest of the round goes on.
    WRITE: ~/Work/Kitty/ — the repo at HEAD 998f1b6 (tree hash pinned in script 0), only:
           new file shaders/FS_lit.frag; shaders/VS_iso.vert (the D161 change only: one new
           output, nothing else in it changes); src/render/render_internal.h,
           src/render/render_frame.cpp, src/render/render_init.cpp, src/app/main.cpp (the
           D160/D162/D163 changes only); src/include/look.h (the D160 field only);
           tests/t-look.cpp (additive: new checks after the existing ones, no existing check or
           HASH line changed). No Makefile change is expected (`make shaders` compiles every
           shaders/*.frag); if one is needed, additive only, and list it as a departure.
           Every other file this round writes goes under build/m3i/ (reports, logs, scratch,
           frames, plants).
    DO NOT EDIT: everything else, in particular shaders/FS_flat.frag, FS_tex.frag, FS_dither.frag,
           FS_ui.frag, src/app/m0_scene.cpp, src/render/render_util.*, src/render/selftest.*,
           src/render/tier.*, src/render/vk_ctx.*, src/sim/, src/include/ (except look.h),
           src/look/, src/platform/, tools/, data/, every existing test and fixture directory
           (tests/rooms/, tests/replays/, tests/look/, tests/pal/, tests/golden/, tests/aros/,
           tests/m2/, …), ~/Work/Kitty/Docs/, ~/Work/Kitty/llm-wiki/, README.md, LICENSE, every
           existing build/<round>/ directory.
    BUILDS: host g++ through the repo Makefile. The AROS cross-build only through the Makefile, with
           the toolchain from the environment (`. Docs/Development/aros-env.sh`); compile and link
           only, never run on a guest.
    RUN: the repo's binaries and tests; build/linux/kitty and build/linux-debug/kitty only with
           --headless and the lavapipe VK_DRIVER_FILES above; the gates below exactly as specified;
           read-only shell commands; small analysis scripts you write under build/m3i/ (Python 3
           standard library only, run with `python3 -I`); the Vulkan4AROS audit script (S-v4a)
           exactly as specified.
    VULKAN4AROS REPO, ~/Work/aros-up/, ~/Work/Opencode/, ~/.claude/: READ-ONLY.
    GIT: read-only (status, log, show, diff, rev-parse, ls-files, archive into build/m3i/). No
           commit, reset, checkout, restore, switch, branch, stash, tag, merge, rebase, push, or
           anything that moves HEAD, the index or a ref, for any reason. The owner commits after
           review.
    PACKAGES: install nothing. WEB: read-only research allowed; post nothing, download no binaries.

Don't ask for, infer, widen or grant any authorization yourself. If the work seems to need
something outside this block, stop that item, mark it FAIL or BLOCKED, and list it in the report.

## Time budget (read this)

Harness2 stops the run at 3 hours. M3g ran out of time just after its report was written: budget
for it. In W0 write `build/m3i/report.md` as a skeleton with all seven section headings, and fill
each section the moment its material exists. Write each gate's census line into
`build/m3i/census.txt` as soon as the gate finishes. Don't re-run a passing gate without a reason.
A lavapipe run of 300 frames takes seconds; don't loop renders needlessly.

## Required reading and tools (before any edit; list each in report section 7)

1. **Skills.** Read and follow every relevant skill in `~/.claude/skills/`, at least:
   `karpathy-guidelines/SKILL.md` (small, surgical changes, verifiable criteria),
   `karpathy-llm-wiki/SKILL.md` (how to query the wikis), `aros-development/SKILL.md` (the AROS
   cross-build gates, "verify before you claim") and `aros-audit/SKILL.md` (S-v4a). If your client
   loads skills itself, use it; otherwise read the files.
2. **The Kitty llm-wiki** (`llm-wiki/` in the repo, read-only): start at `wiki/index.md`; read at
   least `wiki/engine/renderer.md` (the shaders, the five pipelines, "≤ 6 shaders", why nothing
   caches pipelines on AROS, golden images), `wiki/game-design/art-bible.md` (look levels, E3),
   `wiki/process/m3-implementation.md` (M3f, M3g, M3h) and
   `wiki/process/opencode-dispatch-lessons.md`. Read the raw art bible
   `raw/game-design/2026-10-31-art-bible-v2a.md` §2.1 (the L4 colour and shading rows, "top-left
   key light on every level; L4 makes it a real light"), §3.1 (the baked top/left/right value
   relationship) and §11 E3, and the raw engine design
   `raw/engine-design/2026-10-30-engine-design-rev5.md` C21 (≤ 6 shaders: 1 VS, ≤ 5 FS). Full-text
   search `wiki/` and `raw/` for `key light`, `PIXEL_LIGHT`, `true colour`, `sRGB`, `E3`,
   `pipeline`.
3. **The Vulkan4AROS llm-wiki** (`~/Work/projects/Vulkan4Aros/llm-wiki/`, read-only): start at
   `index.md`; consult it for the AROS build facts the S-aros gate relies on (r12, ET_REL, und=0,
   `-ffixed-r12`) and for anything it records about `dFdx`/`dFdy` (derivatives), `OpDPdx`, or
   fragment-shader derivative support in the AROS ICD's SPIR-V VM: FS_lit must later run there.
   Report what it says (or that it says nothing). Where it and this prompt disagree, stop and
   report.
4. **The code you build on**: `shaders/VS_iso.vert` and `shaders/FS_flat.frag` (the `Ubo` and
   `Push` blocks, `vPal`, `vShade`, `pc.tint`); `tools/kitty-shaders.cpp` (glslangValidator `-V
   --target-env vulkan1.3`, then `spirv-val`); `src/render/render_internal.h` (`RendCtx::fs[4]`,
   `pip[5]`, `PIPE_*`); `src/render/render_init.cpp` (`fill_pipe_ci`, `rv_create_pipelines` at about
   line 489, `load_shader`, `setup_resources` and its `shaders=5 pipelines=5` log at about line
   1441, the probe's own shader and pipeline loops at about lines 963, 981 and 1180, the teardown
   at about line 1511); `src/render/render_frame.cpp` (`draw_one`, the pipeline pick
   `r.pip[pipe]`); `src/include/look.h` (`RenderLook`, `LookProfile`, `LOOK_COL_TRUE`, the
   `SHADE` enum); `src/app/main.cpp` (`load_look_file`, `--look`, the debug-only option pattern
   under `KITTY_DEBUG`); `src/app/m0_scene.cpp` (world axes, box faces, `kShade`, which draws use
   `PIPE_FLAT`/`PIPE_NOCULL`); `src/render/render_util.cpp` (`rv_build_vp`, the camera).
5. **Internet research only where the wikis and sources fall short** (for example, the exact
   sRGB transfer functions, or GLSL derivative rules for flat normals). Cite each fact you rely on
   (file:line or URL).
6. **The Vulkan4AROS audit script** (gate S-v4a below).

## What this task is

Today all four levels draw with `FS_flat`, `FS_tex`, `FS_dither` and `FS_ui`, colour comes from
the palette, and each box face carries a baked shade byte. L4 is meant to look modern: true
colour with a real key light. M3i:

- adds a sixth shader, `FS_lit`, and two lit pipelines (the lit twins of `PIPE_FLAT` and
  `PIPE_NOCULL`), created at startup only when the profile is L4 (`COLOUR TRUE`, `SHADE
  PIXEL_LIGHT`);
- lights each pixel of those draws with one fixed top-left key light over a small ambient term,
  in linear light, from the palette colour taken as an sRGB constant, with the face normal worked
  out in the shader from the world position (the M0 scene has no authored normals; authored
  normals come with L4 art);
- leaves every other level, every other draw (`TEX`, `DITHER`, `UI`) and every frame without
  `--look l4` byte-identical.

Point lights (LIGHTS enhanced 4), MSAA, the sRGB render-target format, transparency, fog and
bloom are later rounds.

## Verified facts (measured 2026-12-16 — don't re-derive, don't contradict)

| Fact | Measured |
|---|---|
| Repo | `~/Work/Kitty`, `main` at `998f1b6` (tree `a29d8de1`), clean. Code identical to `f104a13` (M3h); only `llm-wiki/` changed since. |
| Host gates at HEAD | `make test` rc 0 (`t-look checks=1011 fails=0`); `make test-ubsan` rc 0; `build/tools/kitty-lint src` rc 0; `tests/rooms/check.sh`: `CENSUS rooms pass=45 fails=0 blocked=0`; `make linux` and `make linux-debug` rc 0; 72 HASH lines in t-sim … t-look. |
| Headless lavapipe frames | `VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.json build/linux/kitty --headless --frames 300 --dump 0,150,299 --out DIR [--look build/look/lN.lookbin]`, all rc 0, `validation_messages=0`, sha256 prefixes of `frame_000 frame_150 frame_299`: default and `l1`: `878c26097f01fc0c 43998564db836431 1934b465645ac710` (320x256); `l2`: `065f3cd24f9a2a2f 8608a5863ea0ab71 518750d00e29423f` (640x256); `l3` and `l4`: `72fe0b5591da7515 9aa1315f47d42c19 ec06216575e53654` (640x512, identical today). `build/linux-debug/kitty --look l4` gives the same L4 prefixes. Every run logs `shaders=5 pipelines=5 pipeline_ms=…`. System Mesa 26.3.1 lavapipe: compared on this machine only, never stored as goldens. |
| Pixels | The dumped frames are raw B8G8R8A8 (`VK_FORMAT_B8G8R8A8_UNORM` target), `w*h*4` bytes, no header; the clear colour is black. |
| Pipelines | `RendCtx` holds `VkShaderModule vs; VkShaderModule fs[4]; VkPipeline pip[5];` and `enum { PIPE_FLAT = 0, PIPE_NOCULL = 1, PIPE_TEX = 2, PIPE_DITHER = 3, PIPE_UI = 4 }` (`render_internal.h`). `rv_create_pipelines` builds 5 from `fs_idx {0,0,1,2,3}`, cull `{BACK, NONE, BACK, BACK, NONE}`, depth `{1,1,1,1,0}` in one `vkCreateGraphicsPipelines`. `draw_one` binds `r.pip[d.pipe & 7]`. Pipelines are created in `setup_resources` before the first frame and in the probe; nowhere else. |
| Scene | `m0_scene.cpp`: z is up (boxes from z 0.25); walls, floor blocks and the six cats except the last use `PIPE_FLAT`, the prop box `PIPE_NOCULL`, the last cat `PIPE_DITHER` (alpha 0.5), a textured quad `PIPE_TEX`, the UI bar `PIPE_UI`. Each box face has a baked shade byte (`kShade[f]`, read as `vShade`). |
| Camera | `rv_build_vp` (`render_util.cpp`): screen x ∝ `x − y`, screen y ∝ `x + y` and `+z`, depth decreases toward `+x +y +2z` (the viewer is on that side; depth test `LESS_OR_EQUAL`). So of a box, the visible faces are `+z` (top), `+y` (drawn on the screen's left) and `+x` (drawn on the right). |
| Profiles | `data/look/l4.klook`: `COLOUR TRUE`, `SHADE PIXEL_LIGHT`, `LIGHTS 1 4`, `UPSCALE LINEAR`; L1–L3 are `COLOUR PALETTE n` with flat or dithered shading. |
| Shaders | `make shaders` runs `build/tools/kitty-shaders shaders build/spv` over every `shaders/*.vert` and `*.frag`; `aros-pkg` copies every `build/spv/*.spv`. Five shader files today. |
| AROS build | `. Docs/Development/aros-env.sh`; `make aros` rc 0 at `und=0 r12=0`; `make aros-m2 aros-m3a aros-m4a aros-m3d aros-m3e aros-m3f` → six `PASS` lines. |
| Vulkan4AROS audit baseline | `bash ~/Work/projects/Vulkan4Aros/scripts/aros_audit.sh` at `9005c5a5`: rc 0, `Audit complete: 0 error(s), 0 warning(s)`. The sandbox denies `cd` into that directory; M3e–M3h ran it by full path. If it can't run, the gate is BLOCKED. |

## Design deltas (D160–D164 are new — implement exactly; list them in the report)

**D160 — the lit flag.** `struct RenderLook` (`look.h`) gains `u8 lit;` after `linear` (1 only
when the loaded profile has `COLOUR TRUE` and `SHADE PIXEL_LIGHT`, else 0). The default target
(no `--look`) keeps `lit = 0`. `main.cpp`'s `load_look_file` sets it from the profile. Every
existing use of `RenderLook` (the default `{320,256,1,1,0}`, the look log line) keeps working;
add `lit=%u` to the existing `look=…` log line only if no gate or test reads that line verbatim
(check, and say which).

**D161 — FS_lit and the world position.** `VS_iso.vert` gains one output,
`layout(location = 4) out vec3 vWorld;`, set to the morphed position after the model matrix,
`(pc.model * vec4(p, 1.0)).xyz` (for UI vertices, any value: the UI never uses FS_lit). Nothing
else in VS_iso changes, so the other four fragment shaders, which don't read location 4, give
byte-identical frames. New `shaders/FS_lit.frag`, with the same `Ubo` and `Push` blocks as
`FS_flat.frag` and the same inputs plus `layout(location = 4) in vec3 vWorld;`:

    N = normalize(cross(dFdx(vWorld), dFdy(vWorld)));
    if (dot(N, V) < 0.0) N = -N;          // V = normalize(vec3(1.0, 1.0, 2.0)), toward the viewer
    L = normalize(vec3(0.3, 0.6, 1.0));   // the top-left key light, in world space
    albedo = srgb_to_linear(ubo.pal[vPal].rgb) * srgb_to_linear(pc.tint.rgb);
    lin = albedo * (AMBIENT + (1.0 - AMBIENT) * max(dot(N, L), 0.0));   // AMBIENT = 0.25
    fragColor = vec4(linear_to_srgb(lin), 1.0);

`srgb_to_linear` and `linear_to_srgb` are the exact piecewise IEC 61966-2-1 functions (the
0.04045 / 0.0031308 thresholds, 12.92, 1.055, 2.4), applied per channel, not `pow(x, 2.2)`.
`vShade` is ignored: L4's shade comes from the light, not the baked byte. With the visible faces
`+z`, `+y`, `+x`, this L gives top > left > right, art bible §3.1's value order. The constants
live in the shader; a later round moves the light into data. The project now has six shaders
(1 VS, 5 FS), C21's ceiling.

**D162 — the L4 pipeline set.** `RendCtx` grows to `fs[5]` and `pip[7]`, with
`PIPE_LIT_FLAT = 5` and `PIPE_LIT_NOCULL = 6` (internal indices, never written into a scene's
`RDraw::pipe`). In `setup_resources`, only when `r->look.lit` is 1: load `FS_lit` into `fs[4]`
and create the two lit pipelines exactly as `PIPE_FLAT` and `PIPE_NOCULL` are (same cull, depth,
topology, viewport, layout), in the same `vkCreateGraphicsPipelines` call or a second call right
after it, before the first frame. Without `lit`, nothing new is loaded or created, and the log
line stays `shaders=5 pipelines=5`; with `lit` it reads `shaders=6 pipelines=7`. `draw_one`:
when `r.look.lit` and the draw's pipe is `PIPE_FLAT` or `PIPE_NOCULL`, bind the lit twin instead;
every other draw and every non-lit run binds exactly what it binds today. The teardown destroys
whatever was created. The tier probe is unchanged (it draws its own scene with its own 4 shaders
and 5 pipelines; its loops must not touch the new slots, or must handle them being null).
No pipeline is ever created after the first frame.

**D163 — the debug light plant.** A debug-only option `--plant-key-off` (accepted only in
`KITTY_DEBUG` builds, refused in release with the existing "plant options are debug-only"
pattern; it needs `--look` with a lit profile, else refused with usage, rc 2): FS_lit then uses
`max(dot(N, L), 0.0)` replaced by `0.0`, i.e. ambient only. Implement it without a seventh
shader file: pass a flag through `pc.params.y` (unused today; set to 1.0 only under the plant,
0.0 otherwise, so non-plant frames don't change) and have FS_lit multiply the key term by
`1.0 - pc.params.y`.

**D164 — tests and render gates.**

- Append to `tests/t-look.cpp`, after every existing check (no existing check or HASH line
  changes): the lit flag is 1 for `data/look/l4.klook` decoded through the same path
  `load_look_file` uses (or the same rule applied to the parsed profile), and 0 for l1, l2, l3.
  If the rule lives in `main.cpp` and t-look can't reach it, put a small pure helper
  `bool look_is_lit(const LookProfile&)` in `look.h`/`look.cpp` (allowed: list it as a
  departure) and test that. No new HASH line.
- Render gates (scripts under `build/m3i/`; every run with the lavapipe `VK_DRIVER_FILES`,
  `--headless --frames 300 --dump 0,150,299`):
  - **Unchanged levels (S-ab):** default, `--look l1`, `l2` and `l3` frames match the facts'
    prefixes exactly (all three each), and each log reads `shaders=5 pipelines=5`. Also build
    `build/m3i/base/` from `git archive 998f1b6` and compare its default and L3 frames to the new
    build's byte for byte.
  - **L4 lit (S-lit):** `--look l4` frames are 640x512 (1310720 bytes), `validation_messages=0`,
    the log reads `shaders=6 pipelines=7`, two runs are byte-identical, and every dumped frame
    differs from the facts' L3/L4 prefixes. Save `frame_150` of L4 and of L3 as PNG under
    `build/m3i/png/` (a stdlib-only writer is fine) for the reviewer.
  - **The light (S-light):** with `build/linux-debug/kitty --look l4`, compare the lit frames to
    `--plant-key-off` frames pixel by pixel (B, G, R channels): no pixel is darker in any channel
    in the lit frame; at least 20 % of all pixels are strictly brighter in at least one channel;
    and the black background stays black in both. Report the exact counts.
  - **The value order (S-order):** in `frame_000` of the debug L4 run, sample the three visible
    faces of one wall box whose pixels you locate from the camera facts (state how), and show
    mean luminance top > left (`+y`) > right (`+x`). Report the three means and the pixels used.
  - **Refusals (S-refuse):** release `--look l4 --plant-key-off` → refused; debug
    `--plant-key-off` without `--look` and with `--look l3` → rc 2 with usage.

## Work items

1. **W0** — script 0 (`build/m3i/s0.sh`): record HEAD and tree, check both equal the pins and that
   `git status --porcelain` is empty; build `build/m3i/base/` from `git archive 998f1b6`
   (suites, tools, shaders, `make linux` and `make linux-debug`) for the S-hash and S-ab
   baselines; render its default and L3 frames. Write the report skeleton.
2. **W1** — the reading, with notes for report section 7.
3. **W2** — D161's VS_iso output alone, then S-ab at once: every level byte-identical before
   anything else is built on it.
4. **W3** — D160, D161's FS_lit, D162, D163.
5. **W4** — D164's test, the render gates, the plants, the gates, the census, the report.

## Known-bad plants (under `build/m3i/plant/`, applied to a copy, never left in the tree)

(a) FS_lit drops the key term (ambient only, without the plant flag) → S-light FAILs; (b) the
lit twin is bound whenever the pipe is `PIPE_FLAT`, whatever `lit` says → S-ab FAILs (default
frames change, or the run dies because the pipeline is null: either counts, say which); (c) the
lit flag is also set for `COLOUR PALETTE` profiles → S-ab FAILs on L3; (d) the normal is never
flipped toward the viewer → name the gate that catches it, or report it as uncaught and why;
(e) `linear_to_srgb` is skipped (linear values written straight out) → name the gate that
catches it, or report it as uncaught and why. S-canfail counts (a)–(c) as required; report (d)
and (e) as found.

## Acceptance gates (each output in `build/m3i/logs/<name>.out`)

| Gate | Command | PASS when |
|---|---|---|
| S0.pin | script 0 | HEAD `998f1b6`, tree `a29d8de1…` recorded; tree clean at start (stops the round on FAIL) |
| S-host | `make test` | rc 0, every suite rc 0 |
| S-ubsan | `make test-ubsan` | rc 0 |
| S-lint | `build/tools/kitty-lint src` (after `make tools`) | rc 0 |
| S-engine | `make shaders linux linux-debug` | rc 0; `build/spv/FS_lit.spv` exists and passed `spirv-val` |
| S-shaders | `ls shaders` | exactly six files: `VS_iso.vert` and five `.frag` (C21) |
| S-hash | HASH lines of `t-sim`, `t-snapshot`, `t-input`, `t-level`, `t-flowfield`, `t-session`, `t-hub`, `t-seq`, `t-look`, and `make replays` output | byte-identical to `build/m3i/base/`; any change is a FAIL |
| S-rooms | `tests/rooms/check.sh` | `CENSUS rooms pass=45 fails=0 blocked=0`, `ROOMS PASS` |
| S-look | `build/tests/t-look`, run twice | rc 0, `fails=0`, more checks than 1011, the four `HASH look.*` lines unchanged, both runs byte-identical |
| S-ab | D164 unchanged levels | every comparison byte-identical; every log `shaders=5 pipelines=5` |
| S-lit | D164 L4 lit | as specified; PNGs written |
| S-light | D164 the light | no darker pixel; ≥ 20 % strictly brighter; background black in both |
| S-order | D164 the value order | top > left > right, with the numbers |
| S-refuse | D164 refusals | each refused as specified |
| S-canfail | plants (a)–(c) | each FAILs its gate; (d) and (e) reported as found |
| S-aros | `. Docs/Development/aros-env.sh && make aros aros-m2 aros-m3a aros-m4a aros-m3d aros-m3e aros-m3f` | `make aros` rc 0; six `PASS` lines; every `aros-gates:` line at `und=0 r12=0` |
| S-v4a | `bash ~/Work/projects/Vulkan4Aros/scripts/aros_audit.sh` (read-only; temp files only under /tmp) | runs to its summary line and reads `0 error(s), 0 warning(s)`, or its ERROR lines are only environment errors that also appear at `9005c5a5` on a re-run (say which); if it can't run in the sandbox: BLOCKED with the reason, never PASS |

If lavapipe can't run in the sandbox, S-ab, S-lit, S-light, S-order, the render refusals and the
plants are BLOCKED with the error line; everything else still runs.

`build/m3i/census.txt` lists every gate line verbatim and ends
`CENSUS chain ok gates=<n> pass=<n> fails=<n> blocked=<n>`.

## Report (`build/m3i/report.md`)

1. The census, copied from `census.txt`.
2. FAIL and BLOCKED gate lines, copied, nothing appended.
3. D160–D164 as implemented, one line each with file paths; line counts changed per file; the
   exact FS_lit source; the pipeline and shader counts logged with and without L4.
4. Each plant: what it changes, the gate it breaks, the FAIL line (or, for (d) and (e), why it is
   uncaught).
5. Files changed, from `git status --porcelain`, and the full `git diff --stat`.
6. Departures from this prompt: each one, or "none".
7. Reading and research: each skill read, each wiki article read (both wikis, including what the
   Vulkan4AROS wiki says about derivatives in its SPIR-V VM), each design source, web page or file
   relied on, with the fact it gave.

## Stop conditions

Stop the round and report when: script 0 fails; any step would need something outside the
authorization block; S-hash or S-ab shows any change; or a test exposes a defect in existing
`src/`: keep the test, mark FAIL, report the line; don't fix it.
