# M3l dispatch prompt: L4 soft fog (art bible §2.1, §2.3 and E3)

> Source: Docs/Development/dispatch/m3l_l4_soft_fog_opencode_prompt.md (gitignored; this is the committed copy), dispatched in the Claude Code session
> Collected: 2026-12-17
> Published: 2026-12-17

On 2026-12-17 the owner asked to "dispatch the next most logical task to Opencode, same rules".
After M3k the L4 profile's effects line, `FX POOLS FOG BLOOM_ENH`, is still ignored by the
renderer. The art bible's cut order for a slow L4 frame starts with "bloom and fog", so fog has to
exist, switched by the profile, before the L4 test room can be measured against the 40 ms frame.
M3l was chosen as that step: a lit profile with the FX FOG bit sets `RenderLook::fog`; the M0
scene carries one fog setting (sRGB `0.72, 0.76, 0.80`, amount `0.45`, `d_near 9.0`,
`d_far 1.0`), `update_ubo` copies it into two new uniform fields (`UboData` 736 -> 768 bytes),
and FS_lit mixes each lit pixel toward the fog colour by its distance from the viewer, in linear
light. No new shader, no new pipeline; only FS_lit draws are fogged (not the textured quad, the
see-through Kitty or the UI).

Launch: tools/h2/h2_dispatch_launch.sh with --out build/m3l-run, model
nvidia/stepfun-ai/step-5-preview, ref a16b29176af80d46c9059e63cea722e20b28b8aa, harvest
build/m3l. Baselines measured before the dispatch at `a16b291` (code identical to `6489557`):
headless lavapipe, all `validation_messages=0`: L4
`446acd7d0b5b5c02 02d4b86dbbf74b73 4088e34cfb2e59e1`; an L4 profile with its FX line changed to
`FX POOLS BLOOM_ENH` compiles (`bytes=120`) and gives the same three frames; the debug build with
that profile and `--plant-alpha 1` gives `701a81bd745285d4 624fa59daa5b4ece f05d9883e310ab5c`.
The Vulkan4AROS audit at `81f524bc`: "All checks passed".

The gates: L1–L3 and default unchanged; the no-fog L4 equals M3k's L4; L4 fogged, deterministic;
every changed pixel moves toward the fog colour; the far top third changes more than the near
bottom third; the Kitty's pixels are unchanged. Plants (a)–(c) required, (d) reported.

The prompt as dispatched:

# opencode prompt — Kitty: Core Awakening, **M3l** (host only: L4 soft fog, art bible §2.1, §2.3 and E3) (2026-12-17)

## Owner authorization (read first — opencode never edits this block)

    PHASE: M3l (host only). The owner asked on 2026-12-17 for "the next most logical task". M3i–M3k
           (6489557) gave L4 its key light, up to four point lights and a real alpha blend.
           Art bible §2.1 gives L4 "light pools, soft fog, optional bloom (enhanced only)", and
           data/look/l4.klook says `FX POOLS FOG BLOOM_ENH`, but the renderer reads no FX bit yet.
           §2.3's cut order starts with "bloom and fog", so fog has to exist, and be switchable
           by the profile, before the L4 test room can be measured against the 40 ms frame. M3l
           adds distance fog to FS_lit only, switched by the profile's FX FOG bit. L1–L3, the
           default frames and an L4 profile without FOG stay byte-identical.
    BOOTS GRANTED: 0
    LANE: none. Nothing in this round starts an AROS guest, writes to ~/Work/lanes/, or talks to a
           spike server.
    GPU: host lavapipe only, always selected with
           VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.json on every command that creates a
           Vulkan instance. Never run anything on the NVIDIA or the AMD (RADV) driver; never
           unset or widen VK_DRIVER_FILES. If lavapipe can't run in the sandbox, the render gates
           are BLOCKED (never PASS) and the rest of the round goes on.
    WRITE: ~/Work/Kitty/ — the repo at HEAD a16b291 (tree hash pinned in script 0), only:
           shaders/FS_lit.frag (D177 only); src/render/render_internal.h,
           src/render/render_frame.cpp (D176 only); src/app/m0_scene.cpp (D176's fog table
           only); src/app/main.cpp (D175's log field only); src/include/look.h and
           src/look/look.cpp (D175's field and helper only); tests/t-look.cpp (additive: new
           checks after the existing ones, no existing check or HASH line changed). No Makefile
           change is expected; if one is needed, additive only, and list it as a departure. Every
           other file this round writes goes under build/m3l/ (reports, logs, frames, plants,
           scratch profiles).
    DO NOT EDIT: everything else, in particular shaders/VS_iso.vert, FS_flat.frag, FS_tex.frag,
           FS_dither.frag, FS_ui.frag (no seventh shader file: C21 allows 1 VS + 5 FS),
           src/render/render_init.cpp (no new pipeline), src/render/render_util.*,
           src/render/selftest.*, src/render/tier.*, src/render/vk_ctx.*, src/sim/,
           src/include/ (except look.h), src/platform/, tools/, data/ (data/look/l4.klook
           already says FOG), every existing test and fixture directory (tests/rooms/,
           tests/replays/, tests/look/, tests/pal/, tests/golden/, tests/aros/, tests/m2/, …),
           ~/Work/Kitty/Docs/, ~/Work/Kitty/llm-wiki/, README.md, LICENSE, every existing
           build/<round>/ directory.
    BUILDS: host g++ through the repo Makefile. The AROS cross-build only through the Makefile, with
           the toolchain from the environment (`. Docs/Development/aros-env.sh`); compile and link
           only, never run on a guest.
    RUN: the repo's binaries and tests; build/linux/kitty and build/linux-debug/kitty only with
           --headless and the lavapipe VK_DRIVER_FILES above; build/tools/kitty-look to compile
           scratch profiles under build/m3l/; the gates below exactly as specified; read-only
           shell commands; small analysis scripts you write under build/m3l/ (Python 3 standard
           library only, run with `python3 -I`); the Vulkan4AROS audit script (S-v4a) exactly as
           specified.
    VULKAN4AROS REPO, ~/Work/aros-up/, ~/Work/Opencode/, ~/.claude/: READ-ONLY.
    GIT: read-only (status, log, show, diff, rev-parse, ls-files, archive into build/m3l/). No
           commit, reset, checkout, restore, switch, branch, stash, tag, merge, rebase, push, or
           anything that moves HEAD, the index or a ref, for any reason. The owner commits after
           review.
    PACKAGES: install nothing. WEB: read-only research allowed; post nothing, download no binaries.

Don't ask for, infer, widen or grant any authorization yourself. If the work seems to need
something outside this block, stop that item, mark it FAIL or BLOCKED, and list it in the report.

## Time budget (read this first)

Harness2 stops the run at 3 hours. M3i and M3j ran out of time; M3k, smaller, finished. This round
is the same size as M3k. So:

- In W0, write `build/m3l/report.md` as a skeleton with all seven section headings. Fill section 7
  (reading) right after W1 in at most 40 lines, then fill every other section the moment its
  material exists. **Keep the reading short: at most 45 minutes before the first code edit.**
- Write each gate's census line into `build/m3l/census.txt` as soon as the gate finishes. When a
  gate is re-run, **replace** its line; never leave an old FAIL next to a new PASS.
- Compare HASH lines and replay hashes only, never make's `Entering directory` lines or paths.
- **Plants run only in a copy** (`build/m3l/plant/<name>/`, made with `git archive` or `cp -a`
  of the tree), never in the live tree. After the plants, run `git diff --stat` on the live tree
  and compare it with the diff you had before the plants; they must be identical (gate S-clean).
- Order: the render gates, then the plants, then S-clean, then AROS and the audit, then the
  census line and the report.

## Required reading and tools (before any edit; list each in report section 7)

1. **Skills.** Read and follow every relevant skill in `~/.claude/skills/`, at least:
   `karpathy-guidelines/SKILL.md`, `karpathy-llm-wiki/SKILL.md` (how to query the wikis),
   `aros-development/SKILL.md` (the AROS cross-build gates) and `aros-audit/SKILL.md` (S-v4a).
   If your client loads skills itself, use it; otherwise read the files.
2. **The Kitty llm-wiki** (`llm-wiki/` in the repo, read-only): start at `wiki/index.md`; read
   `wiki/engine/renderer.md`, `wiki/game-design/art-bible.md` (look levels, E3), the M3i, M3j and
   M3k sections of `wiki/process/m3-implementation.md`, and
   `wiki/process/opencode-dispatch-lessons.md`. In the raw art bible
   `raw/game-design/2026-10-31-art-bible-v2a.md`, read §2.1 (the L4 effects cell), §2.3 (the
   cut order) and §11 E3. Full-text search `wiki/` and `raw/` for `fog`, `FX`, `colour script`.
3. **The Vulkan4AROS llm-wiki** (`~/Work/projects/Vulkan4Aros/llm-wiki/`, read-only): start at
   `index.md`; consult it for the AROS build facts S-aros relies on, and report what it records
   about the GLSL built-ins D177 uses in its SPIR-V interpreter (`mix`, `clamp`, `dot`, `pow`,
   `step`) and about uniform blocks larger than 736 bytes, with file and line, or say it records
   nothing. Where it and this prompt disagree, stop and report.
4. **The code you build on**: `shaders/FS_lit.frag` (the whole file: `srgb_to_linear`,
   `linear_to_srgb`, the view vector `V`, `lin`, the point-light loop);
   `src/render/render_internal.h` (`UboData` and its `static_assert`s, `RLight`, `RScene`);
   `src/render/render_frame.cpp` (`update_ubo`); `src/app/m0_scene.cpp` (`k_lights` and where
   `m0_scene_build` copies them; the room spans x 0..16, y 0..10, walls to z 2.75);
   `src/include/look.h` and `src/look/look.cpp` (`RenderLook`, `look_is_lit`,
   `look_point_lights`, `look_alpha_blend`, `LookFx` with `LOOK_FX_FOG`, `LookProfile::fx`);
   `src/app/main.cpp` (`load_look_file` and the `look=…` log line).
5. **Internet research only where the wikis and sources fall short** (for example, distance fog
   in linear light). Cite each fact you rely on (file:line or URL).
6. **The Vulkan4AROS audit script** (gate S-v4a below).

## What this task is

- A lit profile whose FX line has `FOG` (only L4 today) sets a new `RenderLook::fog` (D175).
- The M0 scene carries one fog setting, the way it carries its point lights, and `update_ubo`
  copies it into the uniform when the look has fog (D176).
- FS_lit mixes each lit pixel toward the fog colour by how far it is from the viewer, in linear
  light, before the sRGB conversion (D177).
- Tests and render gates (D178).

Nothing else changes: no new shader file, no new pipeline, no scene geometry change, no change for
L1–L3 or the default target. Only the lit draws (FS_lit) are fogged: the textured quad, the
see-through Kitty (FS_dither) and the UI are not. Say so in the report as an open item; don't
change those shaders. Light pools, bloom, linear texture filtering, MSAA and shadows are later
rounds.

## Verified facts (measured 2026-12-17 — don't re-derive, don't contradict)

| Fact | Measured |
|---|---|
| Repo | `~/Work/Kitty`, `main` at `a16b291` (tree `7af576f6`), clean. Code identical to `6489557` (M3k); only `llm-wiki/` changed since. |
| Host gates at HEAD | `make test` rc 0 (`t-look checks=1028 fails=0`); `make test-ubsan` rc 0; `build/tools/kitty-lint src` rc 0; `tests/rooms/check.sh`: `CENSUS rooms pass=45 fails=0 blocked=0`; `make linux` and `make linux-debug` rc 0; 72 HASH lines in t-sim, t-snapshot, t-input, t-level, t-flowfield, t-session, t-hub, t-seq, t-look; `make replays` leaves `tests/replays/` unchanged. |
| Headless lavapipe frames | `VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.json build/linux/kitty --headless --frames 300 --dump 0,150,299 --out DIR [--look build/look/lN.lookbin]` (profiles from `make build/look/lN.lookbin`), all rc 0, `validation_messages=0`. Files are `DIR/frame_000.bgra` etc. sha256 prefixes of `frame_000 frame_150 frame_299`: default and `l1`: `878c26097f01fc0c 43998564db836431 1934b465645ac710` (320x256); `l2`: `065f3cd24f9a2a2f 8608a5863ea0ab71 518750d00e29423f` (640x256); `l3`: `72fe0b5591da7515 9aa1315f47d42c19 ec06216575e53654` (640x512); `l4`: `446acd7d0b5b5c02 02d4b86dbbf74b73 4088e34cfb2e59e1` (640x512). Default/L1–L3 log `shaders=5 pipelines=5`, L4 `shaders=6 pipelines=9`; the `look=` line ends `points=4 alpha=1` on L4. System lavapipe: compared on this machine only, never stored as goldens. |
| No-fog L4 profile | `data/look/l4.klook` with its line `FX POOLS FOG BLOOM_ENH` changed to `FX POOLS BLOOM_ENH` (nothing else) compiles with `build/tools/kitty-look IN OUT` (rc 0, `bytes=120`). At HEAD its frames equal `l4`'s exactly: `446acd7d0b5b5c02 02d4b86dbbf74b73 4088e34cfb2e59e1`. Make it under `build/m3l/` as `l4nofog.klook`/`.lookbin`. |
| Opaque-Kitty debug run | debug `build/linux-debug/kitty --look <l4nofog.lookbin> --plant-alpha 1` at HEAD: `701a81bd745285d4 624fa59daa5b4ece f05d9883e310ab5c`. With `--plant-alpha 1` the sixth Kitty is opaque, so no pixel is a blend. |
| Pixels | Raw B8G8R8A8 UNORM, `w*h*4` bytes, no header (byte order B, G, R, A); the clear colour is black. |
| Uniform | `UboData` = `vp[16]`, `pal[32][4]`, `params[4]`, `lpos[4][4]`, `lcol[4][4]`, `lcount[4]`: 736 bytes, with `static_assert`s on the size and on the offsets of `pal` (64), `params` (576), `lpos` (592) and later fields. Only FS_lit declares the point-light tail; the other shaders declare a shorter prefix, which std140 allows. `update_ubo` writes the whole struct every frame. |
| FS_lit | `V = normalize(vec3(1.0, 1.0, 2.0))` points toward the viewer; `lin` is linear light; the last line is `fragColor = vec4(linear_to_srgb(lin), 1.0)`. The camera is isometric from the +x +y +z side, so the far corner of the room (low x, low y) is at the top of the frame and the near corner at the bottom. |
| Look | `RenderLook { u32 w, h; u32 pw, ph; u8 linear; u8 lit = 0; u8 points = 0; u8 alpha = 0; }`; `LookProfile::fx` is the `LookFx` bit set, `LOOK_FX_FOG = 1u << 2`. Only `data/look/l4.klook` has FOG; L1–L3 aren't lit. |
| Shaders | Six files (`VS_iso.vert` + five `.frag`), C21's ceiling. `make shaders` compiles each with glslangValidator and checks with `spirv-val`. |
| AROS build | `. Docs/Development/aros-env.sh`; `make aros` rc 0 at `und=0 r12=0`; `make aros-m2 aros-m3a aros-m4a aros-m3d aros-m3e aros-m3f` → six `PASS` lines. |
| Vulkan4AROS audit baseline | `bash ~/Work/projects/Vulkan4Aros/scripts/aros_audit.sh` at `81f524bc`: rc 0, "All checks passed". The sandbox denies `cd` into that directory; run it by full path. If it can't run, the gate is BLOCKED. |

## Design deltas (D175–D178 are new — implement exactly; list them in the report)

**D175 — the fog flag.** `RenderLook` gains `u8 fog = 0;` after `alpha`. New pure helper in
`look.h`/`look.cpp`: `bool look_fog(const LookProfile& p)` returns
`(p.fx & LOOK_FX_FOG) != 0 && look_is_lit(p)` (fog lives in FS_lit, so only a lit profile has
it). `load_look_file` sets `lk.fog` from it. Add `fog=%u` to the `look=…` log line after
`alpha=%u`.

**D176 — the scene's fog and the uniform.**
- `render_internal.h`: `struct RFog { float rgb[3]; float amount; float d_near; float d_far; };`
  next to `RLight`, and `RScene` gains `RFog fog;` after `nlight`. `UboData` gains
  `float fogc[4]; float fogd[4];` after `lcount`; the size becomes 768, with new
  `static_assert`s: `offsetof(UboData, fogc) == 736`, `offsetof(UboData, fogd) == 752`, size 768.
  Keep every existing assert as it is except the size one, which becomes 768.
- `m0_scene.cpp`: one fog table next to `k_lights`:
  `rgb = {0.72f, 0.76f, 0.80f}` (an sRGB soft blue-grey), `amount = 0.45f`, `d_near = 9.0f`,
  `d_far = 1.0f`, copied into `s->fog` where the lights are copied. A comment says what each
  value means. Nothing else in the scene changes.
- `update_ubo`: zero all eight fog floats first; then, when `r.look.fog`, `r.look.lit`,
  `r.scene` and `r.scene->fog.amount > 0`: `fogc = (rgb[0], rgb[1], rgb[2], amount)`,
  `fogd = (d_near, d_far, 0, 0)`. Otherwise they stay zero.

**D177 — FS_lit's fog.** Declare `vec4 fogc; vec4 fogd;` after `lcount` in FS_lit's `Ubo` block.
After the point-light loop and before the `fragColor` line, add exactly:

    if (ubo.fogc.w > 0.0) {
        float d = dot(vWorld, V);                         // distance toward the viewer
        float t = clamp((ubo.fogd.x - d) / (ubo.fogd.x - ubo.fogd.y), 0.0, 1.0);
        lin = mix(lin, srgb_to_linear(ubo.fogc.rgb), ubo.fogc.w * t);
    }

with a short comment: `d` grows toward the viewer, so the far corner (small `d`) gets the most
fog, nothing nearer than `d_near` is fogged, and the fog colour is an sRGB constant taken into
linear light like the palette. With `fogc.w == 0` the branch never runs and the frame is exactly
M3k's. Nothing else in FS_lit changes.

**D178 — tests and render gates.**

- Append to `tests/t-look.cpp`, after every existing check: `look_fog` is true for the parsed l4
  profile and false for l1, l2, l3; false for an in-memory copy of l4 with `LOOK_FX_FOG` cleared
  from `fx`; true for a copy of l4 with `fx = LOOK_FX_FOG` only. No new HASH line.
- Render gates (scripts under `build/m3l/`; every run with the lavapipe `VK_DRIVER_FILES`,
  `--headless --frames 300 --dump 0,150,299`):
  - **Unchanged levels (S-ab):** default, `--look l1`, `l2` and `l3` frames match the facts'
    prefixes exactly; each log reads `shaders=5 pipelines=5` and `fog=0`.
  - **No FOG, no change (S-nofog):** release `--look build/m3l/l4nofog.lookbin` frames equal M3k's
    L4 prefixes `446acd7d0b5b5c02 02d4b86dbbf74b73 4088e34cfb2e59e1` exactly; the log says
    `fog=0`.
  - **L4 fogs (S-fog):** release `--look l4` frames are 640x512, `validation_messages=0`, log
    `shaders=6 pipelines=9` and `fog=1`, two runs byte-identical, every frame differs from M3k's
    L4 prefixes. The debug build gives the same three prefixes. Save `frame_150` of L4 and of the
    no-fog run as PNG under `build/m3l/png/`.
  - **Toward the fog colour (S-toward):** debug runs with `--plant-alpha 1`, one with `l4` (`f`)
    and one with `l4nofog` (`n`; its frames must equal the facts' opaque-Kitty prefixes). Let
    `F = (204, 194, 184)` in B, G, R (the fog colour ×255, rounded). For every pixel and channel
    of all three frames: `min(n, F) − 1 ≤ f ≤ max(n, F) + 1`. Report the number of changed
    pixels per frame and the largest change.
  - **More fog far away (S-grad):** in the S-toward `frame_000` pair, among pixels with `f ≠ n`,
    the mean of the largest per-channel `|f − n|` over rows 0–169 (the far, top third) is
    greater than the same mean over rows 342–511 (the near, bottom third); and at least 10 000
    pixels changed in rows 0–169. Report both means and both counts.
  - **The Kitty is not fogged (S-kitty):** the debug pair with `--plant-alpha 0` (the Kitty
    invisible), `l4` against `l4nofog`, compared with the S-toward pair: every pixel where the
    `--plant-alpha 1` and `--plant-alpha 0` runs of `l4nofog` differ (the Kitty's pixels) is
    equal between the two `--plant-alpha 1` runs. Report the count of Kitty pixels.

## Work items

1. **W0** — script 0 (`build/m3l/s0.sh`): record HEAD and tree, check both equal the pins and that
   `git status --porcelain` is empty; build the baseline from `git archive a16b291` into
   `build/m3l/base/` (suites, tools) for S-hash. Write the report skeleton. Make
   `build/m3l/l4nofog.klook`/`.lookbin`.
2. **W1** — the reading (at most 45 minutes); fill report section 7.
3. **W2** — D175–D177; then S-ab and S-nofog before anything else.
4. **W3** — S-fog, S-toward, S-grad, S-kitty.
5. **W4** — D178's t-look checks, the plants (in copies), S-clean, the remaining gates, the
   census, the report.

## Known-bad plants (each in its own copy under `build/m3l/plant/<name>/`, never in the live tree)

(a) `look_fog` ignores the FX bit (true for every lit profile) → S-nofog and the t-look checks
FAIL; (b) the fog colour is pushed as black (`fogc.rgb = 0`) → S-toward FAILs;
(c) `d_near` and `d_far` swapped in the table → S-grad FAILs; (d) `fogc` and `fogd` swapped in
`update_ubo` → name the gate that catches it, or report it uncaught and why.
S-canfail counts (a), (b) and (c) as required; report (d) as found.

## Acceptance gates (each output in `build/m3l/logs/<name>.out`)

| Gate | Command | PASS when |
|---|---|---|
| S0.pin | script 0 | HEAD `a16b291`, tree `7af576f6…` recorded; tree clean at start (stops the round on FAIL) |
| S-host | `make test` | rc 0, every suite rc 0 |
| S-ubsan | `make test-ubsan` | rc 0 |
| S-lint | `build/tools/kitty-lint src` (after `make tools`) | rc 0 |
| S-engine | `make shaders linux linux-debug` | rc 0; `build/spv/FS_lit.spv` passed `spirv-val` |
| S-shaders | `ls shaders` | still exactly six files |
| S-hash | HASH lines of the nine suites above, and `make replays` | the HASH lines byte-identical to `build/m3l/base/`, and `git status --porcelain tests/replays` empty after `make replays` |
| S-rooms | `tests/rooms/check.sh` | `CENSUS rooms pass=45 fails=0 blocked=0`, `ROOMS PASS` |
| S-look | `build/tests/t-look`, run twice | rc 0, `fails=0`, more checks than 1028, the four `HASH look.*` lines unchanged, both runs byte-identical |
| S-ab, S-nofog, S-fog, S-toward, S-grad, S-kitty | D178 | as specified |
| S-canfail | plants (a), (b), (c) | each FAILs its gate; (d) reported as found |
| S-clean | `git diff --stat` before and after the plants | identical, and no plant edit in the live tree |
| S-aros | `. Docs/Development/aros-env.sh && make aros aros-m2 aros-m3a aros-m4a aros-m3d aros-m3e aros-m3f` | `make aros` rc 0; six `PASS` lines; every `aros-gates:` line at `und=0 r12=0` |
| S-v4a | `bash ~/Work/projects/Vulkan4Aros/scripts/aros_audit.sh` (read-only; temp files only under /tmp) | runs to its summary line with 0 errors; if it can't run in the sandbox: BLOCKED with the reason, never PASS |

If lavapipe can't run in the sandbox, the render gates and the render plants are BLOCKED with the
error line; everything else still runs.

`build/m3l/census.txt` lists one line per gate (the latest run only) and ends
`CENSUS chain ok gates=<n> pass=<n> fails=<n> blocked=<n>`.

## Report (`build/m3l/report.md`)

1. The census, copied from `census.txt`.
2. FAIL and BLOCKED gate lines, copied, nothing appended.
3. D175–D178 as implemented, one line each with file paths; line counts changed per file; the
   FS_lit fog block; the logged `look=` and `shaders=` lines for L1–L3, L4 and the no-fog L4.
4. Each plant: what it changes, the gate it breaks, the FAIL line (or why it is uncaught).
5. Files changed, from `git status --porcelain`, and the full `git diff --stat`.
6. Departures from this prompt: each one, or "none".
7. Reading and research (at most 40 lines): each skill read, each wiki article read (both wikis,
   including what the Vulkan4AROS wiki says about the built-ins D177 uses and about uniform block
   size), each design source, web page or file relied on, with the fact it gave.

## Stop conditions

Stop the round and report when: script 0 fails; any step would need something outside the
authorization block; S-hash, S-ab or S-nofog shows any change; or a test exposes a defect in
existing `src/`: keep the test, mark FAIL, report the line; don't fix it.
