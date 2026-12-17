# M3j dispatch prompt: up to four L4 point lights (art bible §2.1 and E3)

> Source: Docs/Development/dispatch/m3j_l4_point_lights_opencode_prompt.md (gitignored; this is the committed copy), dispatched in the Claude Code session
> Collected: 2026-12-17
> Published: 2026-12-17

On 2026-12-17 the owner asked to "dispatch the next most logical task to Opencode, same rules".
M3i gave L4 one key light; art bible §2.1 gives L4 "per-pixel: 1 key light + ≤ 4 point lights",
and §2.3's degradation order cuts "point lights down to 1", so the count must come from the
profile. M3j was chosen as the last lighting piece before the L4 test room: four point lights
authored in the M0 scene, passed through the uniform with a count capped by the profile's
`LIGHTS` value (0 for non-lit profiles), added in FS_lit after the key term with a windowed
inverse-square falloff. No new shader file, no new pipeline; an L4 profile with 0 point lights
must give exactly M3i's L4 frames.

Launch: tools/h2/h2_dispatch_launch.sh with --out build/m3j-run, model
nvidia/stepfun-ai/step-5-preview, ref fca47599c2ed2d1d16ff951c6818dc551ea015f7, harvest
build/m3j. Baselines measured before the dispatch at `fca4759` (code identical to `50a522b`):
headless lavapipe, all `validation_messages=0`: default and L1
`878c26097f01fc0c 43998564db836431 1934b465645ac710`; L3
`72fe0b5591da7515 9aa1315f47d42c19 ec06216575e53654`; L4
`2470d546fd7b3b89 2188e11b2efa0712 44b87b13f4df6caa` (`shaders=6 pipelines=7`). The
Vulkan4AROS audit at `b39f53f7`: `0 error(s), 0 warning(s)`.

Changes to the prompt after M3i's timed-out run: the report is filled as it goes (section 7
before any code), the census keeps one line per gate, compared output uses hash values only,
and the Vulkan4AROS wiki must be reported on for `dFdx`/`dFdy` and uniform-bounded loops.

The prompt as dispatched:

# opencode prompt — Kitty: Core Awakening, **M3j** (host only: up to four L4 point lights, art bible §2.1 and E3) (2026-12-17)

## Owner authorization (read first — opencode never edits this block)

    PHASE: M3j (host only). The owner asked on 2026-12-17 for "the next most logical task". M3i
           (50a522b) gave L4 its own pipeline set: FS_lit lights the flat and no-cull draws per
           pixel with one top-left key light. Art bible §2.1 gives L4 "per-pixel: 1 key light +
           ≤ 4 point lights"; data/look/l4.klook says `LIGHTS 1 4`; §2.3's degradation order cuts
           "point lights down to 1" when L4 misses its frame budget, so the count must come from
           the profile. M3j adds up to four point lights to FS_lit, placed in the M0 scene, passed
           through the uniform, and capped by the profile's point count. L1–L3 and the default
           frames stay byte-identical, and an L4 profile with 0 point lights must give exactly
           M3i's L4 frames. This is the last lighting piece before the L4 test room.
    BOOTS GRANTED: 0
    LANE: none. Nothing in this round starts an AROS guest, writes to ~/Work/lanes/, or talks to a
           spike server.
    GPU: host lavapipe only, always selected with
           VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.json on every command that creates a
           Vulkan instance. Never run anything on the NVIDIA or the AMD (RADV) driver; never
           unset or widen VK_DRIVER_FILES. If lavapipe can't run in the sandbox, the render gates
           are BLOCKED (never PASS) and the rest of the round goes on.
    WRITE: ~/Work/Kitty/ — the repo at HEAD fca4759 (tree hash pinned in script 0), only:
           shaders/FS_lit.frag (D168 only); src/render/render_internal.h,
           src/render/render_frame.cpp (D166/D167 only); src/render/render_init.cpp (only if the
           D167 uniform size needs it; the descriptor range already reads sizeof(UboData));
           src/app/m0_scene.cpp (the D166 light table and its copy into the scene only: no
           geometry, draw or animation change); src/app/main.cpp (D165 only);
           src/include/look.h and src/look/look.cpp (D165's field and helper only);
           tests/t-look.cpp (additive: new checks after the existing ones, no existing check or
           HASH line changed). No Makefile change is expected; if one is needed, additive only,
           and list it as a departure. Every other file this round writes goes under build/m3j/
           (reports, logs, scratch profiles, frames, plants).
    DO NOT EDIT: everything else, in particular shaders/VS_iso.vert, FS_flat.frag, FS_tex.frag,
           FS_dither.frag, FS_ui.frag (no seventh shader file: C21 allows 1 VS + 5 FS),
           src/render/render_util.*, src/render/selftest.*, src/render/tier.*,
           src/render/vk_ctx.*, src/sim/, src/include/ (except look.h), src/platform/, tools/,
           data/, every existing test and fixture directory (tests/rooms/, tests/replays/,
           tests/look/, tests/pal/, tests/golden/, tests/aros/, tests/m2/, …),
           ~/Work/Kitty/Docs/, ~/Work/Kitty/llm-wiki/, README.md, LICENSE, every existing
           build/<round>/ directory.
    BUILDS: host g++ through the repo Makefile. The AROS cross-build only through the Makefile, with
           the toolchain from the environment (`. Docs/Development/aros-env.sh`); compile and link
           only, never run on a guest.
    RUN: the repo's binaries and tests; build/linux/kitty and build/linux-debug/kitty only with
           --headless and the lavapipe VK_DRIVER_FILES above; build/tools/kitty-look to compile
           scratch profiles into build/m3j/; the gates below exactly as specified; read-only shell
           commands; small analysis scripts you write under build/m3j/ (Python 3 standard library
           only, run with `python3 -I`); the Vulkan4AROS audit script (S-v4a) exactly as specified.
    VULKAN4AROS REPO, ~/Work/aros-up/, ~/Work/Opencode/, ~/.claude/: READ-ONLY.
    GIT: read-only (status, log, show, diff, rev-parse, ls-files, archive into build/m3j/). No
           commit, reset, checkout, restore, switch, branch, stash, tag, merge, rebase, push, or
           anything that moves HEAD, the index or a ref, for any reason. The owner commits after
           review.
    PACKAGES: install nothing. WEB: read-only research allowed; post nothing, download no binaries.

Don't ask for, infer, widen or grant any authorization yourself. If the work seems to need
something outside this block, stop that item, mark it FAIL or BLOCKED, and list it in the report.

## Time budget (read this first — M3i ran out of time)

Harness2 stops the run at 3 hours. M3i hit that limit with its plants, files and reading
sections still empty and stale FAIL lines in its census. So:

- In W0, write `build/m3j/report.md` as a skeleton with all seven section headings, and fill each
  section the moment its material exists. Fill section 7 (reading) right after W1, before any
  code.
- Write each gate's census line into `build/m3j/census.txt` as soon as the gate finishes. When a
  gate is re-run, **replace** its line; never leave an old FAIL next to a new PASS.
- Paths in compared output: compare HASH lines and replay hashes only, never make's
  `Entering directory` lines or folder names (M3i's S-hash failed on those alone).
- Run the plants right after the render gates pass, before the AROS and audit gates.
- A lavapipe run of 300 frames takes seconds; don't loop renders needlessly.

## Required reading and tools (before any edit; list each in report section 7)

1. **Skills.** Read and follow every relevant skill in `~/.claude/skills/`, at least:
   `karpathy-guidelines/SKILL.md` (small, surgical changes, verifiable criteria),
   `karpathy-llm-wiki/SKILL.md` (how to query the wikis), `aros-development/SKILL.md` (the AROS
   cross-build gates, "verify before you claim") and `aros-audit/SKILL.md` (S-v4a). If your client
   loads skills itself, use it; otherwise read the files.
2. **The Kitty llm-wiki** (`llm-wiki/` in the repo, read-only): start at `wiki/index.md`; read at
   least `wiki/engine/renderer.md` (the shaders, the five pipelines, "≤ 6 shaders", why nothing
   caches pipelines on AROS, golden images), `wiki/game-design/art-bible.md` (look levels, E3),
   `wiki/process/m3-implementation.md` (M3f–M3i) and
   `wiki/process/opencode-dispatch-lessons.md`. Read the raw art bible
   `raw/game-design/2026-10-31-art-bible-v2a.md` §2.1 (L4 shading "per-pixel: 1 key light + ≤ 4
   point lights"), §2.3 (the L4 degradation order: "point lights down to 1") and §11 E3, and the raw engine design
   `raw/engine-design/2026-10-30-engine-design-rev5.md` C21 (≤ 6 shaders: 1 VS, ≤ 5 FS). Full-text
   search `wiki/` and `raw/` for `point light`, `LIGHTS`, `PIXEL_LIGHT`, `FS_lit`, `E3`,
   `uniform`.
3. **The Vulkan4AROS llm-wiki** (`~/Work/projects/Vulkan4Aros/llm-wiki/`, read-only): start at
   `index.md`; consult it for the AROS build facts the S-aros gate relies on (r12, ET_REL, und=0,
   `-ffixed-r12`) and for anything it records about (a) `dFdx`/`dFdy` (`OpDPdx`, `OpDPdy`, derivatives) and
   (b) loops with a uniform-controlled trip count, in the AROS ICD's SPIR-V VM: FS_lit already
   uses (a) and will use (b), and must later run there. M3i never reported (a): report both,
   with file and line, or say it records nothing. Where it and this prompt disagree, stop and
   report.
4. **The code you build on**: `shaders/FS_lit.frag` (M3i: the key term, `AMBIENT`, the sRGB
   functions, `pc.params.y`); `shaders/FS_flat.frag` (the `Ubo` block); `src/render/render_internal.h`
   (`UboData` and its three `static_assert`s at about line 43, `RScene`, `RendCtx`);
   `src/render/render_frame.cpp` (`update_ubo` at line 6); `src/render/render_init.cpp` (the
   descriptor `bi.range = sizeof(UboData)` at about line 784, the probe's own `UboData` use at about
   lines 1121 and 1189, `setup_resources`); `src/include/look.h` and `src/look/look.cpp`
   (`RenderLook`, `look_is_lit`, `LookProfile::light_key`/`light_points`, `LOOK_MAX_POINT_LIGHTS`,
   the check that lights need `SHADE PIXEL_LIGHT`); `src/app/main.cpp` (`load_look_file`);
   `src/app/m0_scene.cpp` (the 16x10 room, `m0_scene_build`); `tools/kitty-look.cpp` (to compile
   scratch profiles under `build/m3j/`).
5. **Internet research only where the wikis and sources fall short** (for example, a windowed
   inverse-square point-light falloff, or the std140 rules for vec4 arrays). Cite each fact you rely on
   (file:line or URL).
6. **The Vulkan4AROS audit script** (gate S-v4a below).

## What this task is

FS_lit (M3i) lights L4's flat and no-cull draws with one key light over a 0.25 ambient term. M3j:

- authors four point lights in the M0 scene (fixed positions and colours, D166);
- passes them, and how many to use, through the uniform (D167); the count is the smaller of the
  scene's lights and the profile's `LIGHTS` enhanced value, and 0 for every non-lit profile (D165);
- adds each point light's diffuse contribution in FS_lit after the key term, with a windowed
  inverse-square falloff (D168).

Nothing else changes: no new shader file, no new pipeline, no change to VS_iso, L1–L3 or the
default frames. Shadows, specular, MSAA, the sRGB target format, fog and bloom are later rounds.

## Verified facts (measured 2026-12-17 — don't re-derive, don't contradict)

| Fact | Measured |
|---|---|
| Repo | `~/Work/Kitty`, `main` at `fca4759` (tree `ff7b570c`), clean. Code identical to `50a522b` (M3i); only `llm-wiki/` changed since. |
| Host gates at HEAD | `make test` rc 0 (`t-look checks=1015 fails=0`); `make test-ubsan` rc 0; `build/tools/kitty-lint src` rc 0; `tests/rooms/check.sh`: `CENSUS rooms pass=45 fails=0 blocked=0`; `make linux` and `make linux-debug` rc 0; 72 HASH lines in t-sim … t-look; `make replays` leaves `tests/replays/` unchanged. |
| Headless lavapipe frames | `VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.json build/linux/kitty --headless --frames 300 --dump 0,150,299 --out DIR [--look build/look/lN.lookbin]`, all rc 0, `validation_messages=0`, sha256 prefixes of `frame_000 frame_150 frame_299`: default and `l1`: `878c26097f01fc0c 43998564db836431 1934b465645ac710` (320x256); `l2`: `065f3cd24f9a2a2f 8608a5863ea0ab71 518750d00e29423f` (640x256); `l3`: `72fe0b5591da7515 9aa1315f47d42c19 ec06216575e53654` (640x512); `l4`: `2470d546fd7b3b89 2188e11b2efa0712 44b87b13f4df6caa` (640x512). Default/L1–L3 log `shaders=5 pipelines=5`, L4 `shaders=6 pipelines=7`. `build/linux-debug/kitty --look l4` gives the same L4 prefixes; with `--plant-key-off`: `7e18d8492071bbb7 b360c4408c03a62a f5028dcd36c76632`. System lavapipe: compared on this machine only, never stored as goldens. |
| Pixels | Raw B8G8R8A8, `w*h*4` bytes, no header; the clear colour is black. |
| Uniform | `UboData { float vp[16]; float pal[32][4]; float params[4]; }` with `static_assert`s size 592, `pal` at 64, `params` at 576 (`render_internal.h:43–45`); `update_ubo` (`render_frame.cpp:6`) fills it every frame, `params` all 0. The descriptor range is `sizeof(UboData)` (`render_init.cpp:784`); the probe allocates its own `sizeof(UboData)` buffer (about line 1121). Every shader declares the block as `mat4 vp; vec4 pal[32]; vec4 params;`. A shader may declare a shorter prefix of a larger buffer; the other five shaders stay as they are. |
| FS_lit today | `lin = albedo * (AMBIENT + (1.0 - AMBIENT) * key)`, `key = max(dot(N, L), 0.0) * (1.0 - pc.params.y)`, `AMBIENT = 0.25`, then `fragColor = vec4(linear_to_srgb(lin), 1.0)`; `N` from `dFdx`/`dFdy` of `vWorld`, flipped toward `V = normalize(vec3(1,1,2))`. |
| Look | `RenderLook { u32 w, h; u32 pw, ph; u8 linear; u8 lit = 0; }` (`look.h`); `look_is_lit(p)` is `COLOUR TRUE && SHADE PIXEL_LIGHT`; `load_look_file` (`main.cpp`) sets `lit`. `LookProfile::light_points` is 0..4 (`LOOK_MAX_POINT_LIGHTS = 4`), and `look_check` refuses nonzero lights without `SHADE PIXEL_LIGHT`. Only `data/look/l4.klook` has lights: `LIGHTS 1 4`. |
| Scene | `m0_scene.cpp`: a 16x10 room of unit cells (x 0..16, y 0..10), z up, boxes from z 0.25; `RScene` (`render_internal.h`) holds verts, indices, 64 draws and a `DrawList`. |
| Shaders | Six files (`VS_iso.vert` + five `.frag`), C21's ceiling. `make shaders` compiles every file with glslangValidator and checks with `spirv-val`. |
| AROS build | `. Docs/Development/aros-env.sh`; `make aros` rc 0 at `und=0 r12=0`; `make aros-m2 aros-m3a aros-m4a aros-m3d aros-m3e aros-m3f` → six `PASS` lines. |
| Vulkan4AROS audit baseline | `bash ~/Work/projects/Vulkan4Aros/scripts/aros_audit.sh` at `b39f53f7`: rc 0, `Audit complete: 0 error(s), 0 warning(s)`. The sandbox denies `cd` into that directory; run it by full path. If it can't run, the gate is BLOCKED. |

## Design deltas (D165–D169 are new — implement exactly; list them in the report)

**D165 — the point count.** `RenderLook` gains `u8 points = 0;` after `lit`. New pure helper in
`look.h`/`look.cpp`: `u32 look_point_lights(const LookProfile& p)` returns `p.light_points` when
`look_is_lit(p)`, else 0. `load_look_file` sets `lk.points` from it. The default target keeps 0.
Add `points=%u` to the existing `look=…` log line (nothing reads it verbatim; M3i checked).

**D166 — the scene's lights.** `render_internal.h` gains
`struct RLight { float pos[3]; float radius; float rgb[3]; float intensity; };` and `RScene`
gains `RLight lights[4]; u32 nlight;`. `m0_scene_build` sets exactly these four (world units,
linear colour), from one `const` table at file scope:

| # | pos (x, y, z) | radius | rgb | intensity |
|---|---|---|---|---|
| 0 | (4.0, 3.0, 1.5) | 4.0 | (1.0, 0.6, 0.3) | 1.0 |
| 1 | (12.0, 3.0, 1.5) | 4.0 | (0.3, 0.6, 1.0) | 1.0 |
| 2 | (4.0, 8.0, 1.5) | 4.0 | (0.4, 1.0, 0.5) | 1.0 |
| 3 | (12.0, 8.0, 1.5) | 4.0 | (1.0, 0.4, 0.8) | 1.0 |

`nlight = 4`. No other scene change.

**D167 — the uniform.** `UboData` gains, after `params`: `float lpos[4][4];` (xyz, radius),
`float lcol[4][4];` (rgb, intensity) and `float lcount[4];` (x = lights to use, as a float; y–w 0).
New `static_assert`s: size 736, `lpos` at 592, `lcol` at 656, `lcount` at 720; the existing three
stay. `update_ubo` fills them every frame: `n = r.look.lit ? min(scene nlight, r.look.points) : 0`;
the first `n` entries from the scene, every other entry 0, `lcount[0] = (float)n`. If no scene is
set, `n = 0`. Only FS_lit declares the longer block:
`mat4 vp; vec4 pal[32]; vec4 params; vec4 lpos[4]; vec4 lcol[4]; vec4 lcount;`. The other five
shaders keep their shorter block unchanged.

**D168 — FS_lit's point lights.** After `lin` is computed exactly as today (don't touch the key
expression or its operand order), add:

    int n = int(ubo.lcount.x);
    for (int i = 0; i < n; i++) {
        vec3 d = ubo.lpos[i].xyz - vWorld;
        float dist = length(d);
        float f = clamp(1.0 - pow(dist / ubo.lpos[i].w, 4.0), 0.0, 1.0);
        float att = f * f / (dist * dist + 1.0);
        lin += albedo * ubo.lcol[i].rgb * (ubo.lcol[i].w * att * max(dot(N, d / max(dist, 1e-4)), 0.0));
    }

then `fragColor = vec4(linear_to_srgb(lin), 1.0)` as today. The falloff is the windowed
inverse-square form (zero at the radius); cite where you confirmed it. With `n = 0` the loop
doesn't run, so an L4 profile with no point lights must give exactly M3i's frames.

**D169 — tests and render gates.**

- Append to `tests/t-look.cpp`, after every existing check: `look_point_lights` is 4 for the
  parsed l4 profile and 0 for l1, l2, l3; and it is 0 for a lit profile copy with
  `light_points = 0` and 2 for one with 2 (built in memory from the l4 profile). No new HASH line.
- Scratch profiles: copy `data/look/l4.klook` to `build/m3j/look/l4p0.klook`, `l4p1.klook` with
  only the `LIGHTS` line changed to `LIGHTS 1 0` and `LIGHTS 1 1`, and compile each with
  `build/tools/kitty-look` into `build/m3j/look/*.lookbin`. Report both `kitty-look` lines.
- Render gates (scripts under `build/m3j/`; every run with the lavapipe `VK_DRIVER_FILES`,
  `--headless --frames 300 --dump 0,150,299`):
  - **Unchanged levels (S-ab):** default, `--look l1`, `l2` and `l3` frames match the facts'
    prefixes exactly, and each log reads `shaders=5 pipelines=5`.
  - **Zero points (S-zero):** `--look build/m3j/look/l4p0.lookbin` frames match M3i's L4 prefixes
    `2470d546fd7b3b89 2188e11b2efa0712 44b87b13f4df6caa` exactly; log `shaders=6 pipelines=7`,
    `points=0`. If they don't match, the gate FAILs: report the count of differing pixels and the
    largest channel difference, and go on with the other gates (this one does not stop the round).
  - **L4 with four points (S-points):** `--look l4` frames are 640x512, `validation_messages=0`,
    log `points=4`, two runs byte-identical, every frame differs from M3i's L4 prefixes. Save
    `frame_150` of L4 (4 points) and of `l4p0` as PNG under `build/m3j/png/` for the reviewer.
  - **Light only adds (S-add):** comparing the 4-point frames to the `l4p0` frames pixel by pixel
    (B, G, R): no pixel darker in any channel; at least 5 % of pixels strictly brighter in at least
    one channel; the black background stays black in both. Report the counts.
  - **The cap (S-cap):** `l4p1` frames differ from both `l4p0` and 4-point frames, and the summed
    B+G+R over `frame_000` is strictly increasing: `l4p0` < `l4p1` < 4 points. Report the sums.
  - **Locality (S-local):** project light 0's position and light 1's position to screen pixels
    through `rv_build_vp` (state the formula and the pixels; write the projection in your script,
    don't change the engine). In `frame_000`, the mean R−B over a 15x15 window around light 0's
    pixel rises from `l4p0` to `l4p1` (light 0 is warm), and the same window around light 1's
    pixel is unchanged between `l4p0` and `l4p1` (only light 0 is on at `l4p1`). Report the
    numbers.

## Work items

1. **W0** — script 0 (`build/m3j/s0.sh`): record HEAD and tree, check both equal the pins and that
   `git status --porcelain` is empty; build the baseline from `git archive fca4759` into
   `build/m3j/base/` (suites, tools) for S-hash. Write the report skeleton.
2. **W1** — the reading; fill report section 7 before any code.
3. **W2** — D165 and D166 and D167 without the shader change; then S-ab and S-zero with the
   unchanged FS_lit (lights are in the uniform but unused): every frame byte-identical, before the
   shader changes.
4. **W3** — D168; then S-zero again, S-points, S-add, S-cap, S-local.
5. **W4** — D169's test, the plants, the remaining gates, the census, the report.

## Known-bad plants (under `build/m3j/plant/`, applied to a copy, never left in the tree)

(a) `update_ubo` ignores the profile cap and always uses all scene lights → S-cap FAILs (and
S-zero); (b) the light count is set for non-lit profiles too (and FS_lit stays unused there) →
name what catches it, or report it uncaught and why; (c) the falloff window is dropped
(`f = 1.0`) → name the gate that catches it, or report it uncaught and why; (d) `look_point_lights`
returns `light_points` without checking `look_is_lit` → the D169 t-look checks FAIL only if a
non-lit profile has points, so name what catches it or report it uncaught; (e) the point term is
added before the key term so the key expression changes → S-zero FAILs or not: report which.
S-canfail counts (a) and (e) as required; report (b)–(d) as found.

## Acceptance gates (each output in `build/m3j/logs/<name>.out`)

| Gate | Command | PASS when |
|---|---|---|
| S0.pin | script 0 | HEAD `fca4759`, tree `ff7b570c…` recorded; tree clean at start (stops the round on FAIL) |
| S-host | `make test` | rc 0, every suite rc 0 |
| S-ubsan | `make test-ubsan` | rc 0 |
| S-lint | `build/tools/kitty-lint src` (after `make tools`) | rc 0 |
| S-engine | `make shaders linux linux-debug` | rc 0; `build/spv/FS_lit.spv` passed `spirv-val` |
| S-shaders | `ls shaders` | still exactly six files |
| S-hash | HASH lines of `t-sim`, `t-snapshot`, `t-input`, `t-level`, `t-flowfield`, `t-session`, `t-hub`, `t-seq`, `t-look`, and the replay hashes from `make replays` | the HASH lines byte-identical to `build/m3j/base/`, and `git status --porcelain tests/replays` empty after `make replays` |
| S-rooms | `tests/rooms/check.sh` | `CENSUS rooms pass=45 fails=0 blocked=0`, `ROOMS PASS` |
| S-look | `build/tests/t-look`, run twice | rc 0, `fails=0`, more checks than 1015, the four `HASH look.*` lines unchanged, both runs byte-identical |
| S-ab | D169 | as specified |
| S-zero | D169 | as specified |
| S-points | D169 | as specified; PNGs written |
| S-add | D169 | as specified |
| S-cap | D169 | as specified |
| S-local | D169 | as specified |
| S-canfail | plants (a), (e) | each FAILs its gate; (b)–(d) reported as found |
| S-aros | `. Docs/Development/aros-env.sh && make aros aros-m2 aros-m3a aros-m4a aros-m3d aros-m3e aros-m3f` | `make aros` rc 0; six `PASS` lines; every `aros-gates:` line at `und=0 r12=0` |
| S-v4a | `bash ~/Work/projects/Vulkan4Aros/scripts/aros_audit.sh` (read-only; temp files only under /tmp) | runs to its summary line and reads `0 error(s), 0 warning(s)`; if it can't run in the sandbox: BLOCKED with the reason, never PASS |

If lavapipe can't run in the sandbox, the render gates and the render plants are BLOCKED with the
error line; everything else still runs.

`build/m3j/census.txt` lists one line per gate (the latest run only) and ends
`CENSUS chain ok gates=<n> pass=<n> fails=<n> blocked=<n>`.

## Report (`build/m3j/report.md`)

1. The census, copied from `census.txt`.
2. FAIL and BLOCKED gate lines, copied, nothing appended.
3. D165–D169 as implemented, one line each with file paths; line counts changed per file; the
   exact new FS_lit loop; the logged counts with and without L4.
4. Each plant: what it changes, the gate it breaks, the FAIL line (or why it is uncaught).
5. Files changed, from `git status --porcelain`, and the full `git diff --stat`.
6. Departures from this prompt: each one, or "none".
7. Reading and research: each skill read, each wiki article read (both wikis, including what the
   Vulkan4AROS wiki says about derivatives and uniform-bounded loops in its SPIR-V VM), each design
   source, web page or file relied on, with the fact it gave.

## Stop conditions

Stop the round and report when: script 0 fails; any step would need something outside the
authorization block; S-hash or S-ab shows any change; or a test exposes a defect in existing
`src/`: keep the test, mark FAIL, report the line; don't fix it.
