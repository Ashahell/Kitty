# M3k dispatch prompt: L4 alpha-blend transparency (art bible §2.1 and E3)

> Source: Docs/Development/dispatch/m3k_l4_alpha_blend_opencode_prompt.md (gitignored; this is the committed copy), dispatched in the Claude Code session
> Collected: 2026-12-17
> Published: 2026-12-17

On 2026-12-17 the owner asked to "dispatch the next most logical task to Opencode, same rules".
After M3j the only M3 item left is the L4 test room, and the renderer still ignores most of the L4
profile. `data/look/l4.klook` says `TRANSP ALPHA`, but every level draws see-through objects with
FS_dither's ordered dither (the M0 scene's sixth Kitty, alpha 0.5). M3k was chosen as the next L4
look feature: a profile with `TRANSP ALPHA` sets `RenderLook::alpha`; the renderer builds one more
pipeline, `PIPE_ALPHA` (FS_dither with blending on and depth writes off), draws dither draws after
all opaque ones, and FS_dither gains one branch that outputs the alpha instead of discarding. The
shader count stays at six; L4 logs `shaders=6 pipelines=8`. Two debug-only plants
(`--plant-alpha-off`, `--plant-alpha V`) make the blend checkable: at alpha 1 and 0 it must equal
the old path byte for byte, and the default frame must be their average within 1 per channel.

Launch: tools/h2/h2_dispatch_launch.sh with --out build/m3k-run, model
nvidia/stepfun-ai/step-5-preview, ref 4ea7721c7e1342be5d098fce8d7c2b432b308b68, harvest
build/m3k. Baselines measured before the dispatch at `4ea7721` (code identical to `8305535`):
headless lavapipe, all `validation_messages=0`: default and L1
`878c26097f01fc0c 43998564db836431 1934b465645ac710`; L3
`72fe0b5591da7515 9aa1315f47d42c19 ec06216575e53654`; L4
`82a850a12b7a317e 9e2e1ac909517f99 d74dafdf4eb317fa` (`shaders=6 pipelines=7`, release and
debug builds alike). The Vulkan4AROS audit at `b39f53f7`: "All checks passed".

Changes to the prompt after M3i and M3j both timed out: the round is deliberately small, the
reading is capped at 45 minutes and report section 7 at 40 lines, plants run only in copies of
the tree, and a new gate (S-clean) checks that the live tree's diff is unchanged after the plants,
because M3j left a planted line in the live tree.

The prompt as dispatched:

# opencode prompt — Kitty: Core Awakening, **M3k** (host only: L4 alpha-blend transparency, art bible §2.1 and E3) (2026-12-17)

## Owner authorization (read first — opencode never edits this block)

    PHASE: M3k (host only). The owner asked on 2026-12-17 for "the next most logical task". M3i
           and M3j (8305535) gave L4 its lighting: FS_lit with a key light and up to four point
           lights. Art bible §2.1 gives L4 "alpha blend" transparency, and data/look/l4.klook
           says `TRANSP ALPHA`, but every level still draws see-through objects with FS_dither's
           ordered dither (the M0 scene's sixth Kitty, alpha 0.5). M3k gives L4 a real alpha
           blend through one new pipeline that reuses FS_dither, so the shader count stays at
           six. L1–L3, the default frames and L4's opaque pixels stay as they are. This is the
           last L4 look feature before the L4 test room.
    BOOTS GRANTED: 0
    LANE: none. Nothing in this round starts an AROS guest, writes to ~/Work/lanes/, or talks to a
           spike server.
    GPU: host lavapipe only, always selected with
           VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.json on every command that creates a
           Vulkan instance. Never run anything on the NVIDIA or the AMD (RADV) driver; never
           unset or widen VK_DRIVER_FILES. If lavapipe can't run in the sandbox, the render gates
           are BLOCKED (never PASS) and the rest of the round goes on.
    WRITE: ~/Work/Kitty/ — the repo at HEAD 4ea7721 (tree hash pinned in script 0), only:
           shaders/FS_dither.frag (D172 only); src/render/render_internal.h,
           src/render/render_frame.cpp, src/render/render_init.cpp (D171–D173 only);
           src/app/main.cpp (D170 and D173's debug options only); src/include/look.h and
           src/look/look.cpp (D170's field and helper only); tests/t-look.cpp (additive: new
           checks after the existing ones, no existing check or HASH line changed). No Makefile
           change is expected; if one is needed, additive only, and list it as a departure. Every
           other file this round writes goes under build/m3k/ (reports, logs, frames, plants).
    DO NOT EDIT: everything else, in particular shaders/VS_iso.vert, FS_flat.frag, FS_tex.frag,
           FS_ui.frag, FS_lit.frag (no seventh shader file: C21 allows 1 VS + 5 FS),
           src/app/m0_scene.cpp (no scene change: the sixth Kitty keeps PIPE_DITHER and alpha
           0.5), src/render/render_util.*, src/render/selftest.*, src/render/tier.*,
           src/render/vk_ctx.*, src/sim/, src/include/ (except look.h), src/platform/, tools/,
           data/, every existing test and fixture directory (tests/rooms/, tests/replays/,
           tests/look/, tests/pal/, tests/golden/, tests/aros/, tests/m2/, …),
           ~/Work/Kitty/Docs/, ~/Work/Kitty/llm-wiki/, README.md, LICENSE, every existing
           build/<round>/ directory.
    BUILDS: host g++ through the repo Makefile. The AROS cross-build only through the Makefile, with
           the toolchain from the environment (`. Docs/Development/aros-env.sh`); compile and link
           only, never run on a guest.
    RUN: the repo's binaries and tests; build/linux/kitty and build/linux-debug/kitty only with
           --headless and the lavapipe VK_DRIVER_FILES above; the gates below exactly as
           specified; read-only shell commands; small analysis scripts you write under build/m3k/
           (Python 3 standard library only, run with `python3 -I`); the Vulkan4AROS audit script
           (S-v4a) exactly as specified.
    VULKAN4AROS REPO, ~/Work/aros-up/, ~/Work/Opencode/, ~/.claude/: READ-ONLY.
    GIT: read-only (status, log, show, diff, rev-parse, ls-files, archive into build/m3k/). No
           commit, reset, checkout, restore, switch, branch, stash, tag, merge, rebase, push, or
           anything that moves HEAD, the index or a ref, for any reason. The owner commits after
           review.
    PACKAGES: install nothing. WEB: read-only research allowed; post nothing, download no binaries.

Don't ask for, infer, widen or grant any authorization yourself. If the work seems to need
something outside this block, stop that item, mark it FAIL or BLOCKED, and list it in the report.

## Time budget (read this first — M3i and M3j both ran out of time)

Harness2 stops the run at 3 hours. M3i and M3j hit that limit; M3j's census held one line and its
report sections 1–6 were still "(to fill)". This round is deliberately small. So:

- In W0, write `build/m3k/report.md` as a skeleton with all seven section headings. Fill section 7
  (reading) right after W1 in at most 40 lines, then fill every other section the moment its
  material exists. **Keep the reading short: at most 45 minutes before the first code edit.**
- Write each gate's census line into `build/m3k/census.txt` as soon as the gate finishes. When a
  gate is re-run, **replace** its line; never leave an old FAIL next to a new PASS.
- Compare HASH lines and replay hashes only, never make's `Entering directory` lines or paths.
- **Plants run only in a copy** (`build/m3k/plant/<name>/`, made with `git archive` or `cp -a`
  of the tree), never in the live tree. M3j left a planted line in the live tree: after the
  plants, run `git diff --stat` on the live tree and compare it with the diff you had before the
  plants; they must be identical (gate S-clean).
- Order: the render gates, then the plants, then S-clean, then AROS and the audit, then the
  census line and the report.

## Required reading and tools (before any edit; list each in report section 7)

1. **Skills.** Read and follow every relevant skill in `~/.claude/skills/`, at least:
   `karpathy-guidelines/SKILL.md`, `karpathy-llm-wiki/SKILL.md` (how to query the wikis),
   `aros-development/SKILL.md` (the AROS cross-build gates) and `aros-audit/SKILL.md` (S-v4a).
   If your client loads skills itself, use it; otherwise read the files.
2. **The Kitty llm-wiki** (`llm-wiki/` in the repo, read-only): start at `wiki/index.md`; read
   `wiki/engine/renderer.md`, `wiki/game-design/art-bible.md` (look levels, E3), the M3i and M3j
   sections of `wiki/process/m3-implementation.md`, and `wiki/process/opencode-dispatch-lessons.md`.
   In the raw art bible `raw/game-design/2026-10-31-art-bible-v2a.md`, read §2.1 (the L4
   transparency cell) and §11 E3. Full-text search `wiki/` and `raw/` for `alpha blend`,
   `TRANSP`, `dither`, `transparen`.
3. **The Vulkan4AROS llm-wiki** (`~/Work/projects/Vulkan4Aros/llm-wiki/`, read-only): start at
   `index.md`; consult it for the AROS build facts S-aros relies on, and report what it records
   about colour blending (`blendEnable`, `VK_BLEND_FACTOR_SRC_ALPHA`, blend state) in the AROS
   ICD, with file and line, or say it records nothing. Where it and this prompt disagree, stop
   and report.
4. **The code you build on**: `shaders/FS_dither.frag` (the Bayer discard, `pc.tint.a`);
   `src/render/render_init.cpp` (`fill_pipe_ci` with its `ba` blend attachment and `ds` depth state
   at about lines 450–480, `rv_create_pipelines` at about line 496, the pipeline destroy loop at
   about line 1534, the probe's own destroy loop at about line 977); `src/render/render_internal.h`
   (the `PIPE_*` enum, `RendCtx::pip[7]`, `plant_key_off`, `r_set_key_off`);
   `src/render/render_frame.cpp` (`draw_one`, `r_draw`, `r_overlay`); `src/include/look.h` and
   `src/look/look.cpp` (`RenderLook`, `look_is_lit`, `look_point_lights`, `LookTransp`
   `LOOK_TR_DITHER`/`LOOK_TR_ALPHA`, and `look_check`, which refuses `TRANSP DITHER` with
   `COLOUR TRUE` and `TRANSP ALPHA` with a palette); `src/app/main.cpp` (`load_look_file`, how
   `--plant-key-off` is parsed and refused in release builds); `src/app/m0_scene.cpp` (the sixth
   Kitty's `PIPE_DITHER` draw with alpha 0.5, read only).
5. **Internet research only where the wikis and sources fall short** (for example, the Vulkan
   blend-factor equations). Cite each fact you rely on (file:line or URL).
6. **The Vulkan4AROS audit script** (gate S-v4a below).

## What this task is

- A profile with `TRANSP ALPHA` (only L4 today) sets a new `RenderLook::alpha` (D170).
- Under it, the renderer builds one more pipeline, `PIPE_ALPHA`: FS_dither with blending on and
  depth writes off (D171), and FS_dither skips its discard and outputs the alpha when a push
  constant says so (D172).
- Under it, `r_draw` draws every `PIPE_DITHER` draw after all other non-UI draws, through
  `PIPE_ALPHA` (D173).
- Two debug-only plants make the blend checkable exactly (D173), and the tests and gates (D174).

Nothing else changes: no new shader file, no scene change, no change for L1–L3 or the default
target, and blending happens on the stored 8-bit values of the UNORM target (an sRGB target format
is a later round: say so in the report, don't change it). Fog, bloom, linear texture filtering,
MSAA and shadows are later rounds.

## Verified facts (measured 2026-12-17 — don't re-derive, don't contradict)

| Fact | Measured |
|---|---|
| Repo | `~/Work/Kitty`, `main` at `4ea7721` (tree `57c4f819`), clean. Code identical to `8305535` (M3j); only `llm-wiki/` changed since. |
| Host gates at HEAD | `make test` rc 0 (`t-look checks=1022 fails=0`); `make test-ubsan` rc 0; `build/tools/kitty-lint src` rc 0; `tests/rooms/check.sh`: `CENSUS rooms pass=45 fails=0 blocked=0`; `make linux` and `make linux-debug` rc 0; 72 HASH lines in t-sim, t-snapshot, t-input, t-level, t-flowfield, t-session, t-hub, t-seq, t-look; `make replays` leaves `tests/replays/` unchanged. |
| Headless lavapipe frames | `VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.json build/linux/kitty --headless --frames 300 --dump 0,150,299 --out DIR [--look build/look/lN.lookbin]` (profiles from `make build/look/lN.lookbin`), all rc 0, `validation_messages=0`. Files are `DIR/frame_000.bgra` etc. sha256 prefixes of `frame_000 frame_150 frame_299`: default and `l1`: `878c26097f01fc0c 43998564db836431 1934b465645ac710` (320x256); `l2`: `065f3cd24f9a2a2f 8608a5863ea0ab71 518750d00e29423f` (640x256); `l3`: `72fe0b5591da7515 9aa1315f47d42c19 ec06216575e53654` (640x512); `l4`: `82a850a12b7a317e 9e2e1ac909517f99 d74dafdf4eb317fa` (640x512). Default/L1–L3 log `shaders=5 pipelines=5 … points=0`, L4 `shaders=6 pipelines=7 … points=4`. System lavapipe: compared on this machine only, never stored as goldens. |
| Pixels | Raw B8G8R8A8 UNORM, `w*h*4` bytes, no header; the clear colour is black. The render target and the swapchain are `VK_FORMAT_B8G8R8A8_UNORM`; depth is `VK_FORMAT_D32_SFLOAT`. |
| Pipelines | `rv_create_pipelines` builds `n = r.look.lit ? 7 : 5` pipelines with `fs_idx {0,0,1,2,3,4,4}`, `cull {BACK,NONE,BACK,BACK,NONE,BACK,NONE}`, `depth {1,1,1,1,0,1,1}` (depth test and write together). `fill_pipe_ci` sets `ba.blendEnable = VK_FALSE`. `RendCtx::pip[7]`; the destroy loop runs `i < 7`. Enum: `PIPE_FLAT 0, NOCULL 1, TEX 2, DITHER 3, UI 4, LIT_FLAT 5, LIT_NOCULL 6`; `draw_one` masks `d.pipe & 7u`. |
| Draws | `r_draw` draws every non-UI draw in scene order; `r_overlay` draws the UI ones. `draw_one` pushes `tint = (1,1,1, d.alpha > 0 ? d.alpha : 1)`, `params = (d.w, plant_key_off ? 1 : 0, pipe == UI ? 1 : 0, 0)`. The M0 scene has one `PIPE_DITHER` draw, the sixth Kitty, alpha 0.5, drawn before the textured quad and the UI. |
| FS_dither | discards when `pc.tint.a < (bayer[by*4+bx] + 0.5) / 16.0`, else `fragColor = vec4(ubo.pal[vPal].rgb * vShade * texture(tex, vUv * 2.0).rgb * pc.tint.rgb, 1.0)`. So alpha 1.0 discards nothing and alpha 0.0 discards everything. |
| Look | `RenderLook { u32 w, h; u32 pw, ph; u8 linear; u8 lit = 0; u8 points = 0; }`; `LookTransp { LOOK_TR_DITHER = 0, LOOK_TR_ALPHA = 1 }`; `look_check` refuses `DITHER` with `COLOUR TRUE` and `ALPHA` with a palette, so a scratch L4 profile with `TRANSP DITHER` can't be made: the debug plants below stand in for it. Only `data/look/l4.klook` says `TRANSP ALPHA`. |
| Shaders | Six files (`VS_iso.vert` + five `.frag`), C21's ceiling. `make shaders` compiles each with glslangValidator and checks with `spirv-val`. |
| AROS build | `. Docs/Development/aros-env.sh`; `make aros` rc 0 at `und=0 r12=0`; `make aros-m2 aros-m3a aros-m4a aros-m3d aros-m3e aros-m3f` → six `PASS` lines. |
| Vulkan4AROS audit baseline | `bash ~/Work/projects/Vulkan4Aros/scripts/aros_audit.sh` at `b39f53f7`: rc 0, "All checks passed". The sandbox denies `cd` into that directory; run it by full path. If it can't run, the gate is BLOCKED. |

## Design deltas (D170–D174 are new — implement exactly; list them in the report)

**D170 — the alpha flag.** `RenderLook` gains `u8 alpha = 0;` after `points`. New pure helper in
`look.h`/`look.cpp`: `bool look_alpha_blend(const LookProfile& p)` returns
`p.transp == LOOK_TR_ALPHA`. `load_look_file` sets `lk.alpha` from it. Add `alpha=%u` to the
existing `look=…` log line after `points=%u`.

**D171 — the alpha pipeline.** `PIPE_ALPHA = 7` joins the enum; `RendCtx::pip` becomes `pip[8]`,
and the destroy loop covers 8. `rv_create_pipelines` builds pipeline 7 only when `r.look.alpha`:
FS_dither (`fs[2]`'s slot as today's `PIPE_DITHER` uses it), cull BACK, depth test on
(`LESS_OR_EQUAL`), **depth write off**, and the colour attachment
`blendEnable = VK_TRUE`, colour `SRC_ALPHA` / `ONE_MINUS_SRC_ALPHA` / `ADD`, alpha `ONE` /
`ONE_MINUS_SRC_ALPHA` / `ADD`. Every other pipeline keeps exactly today's state (give
`fill_pipe_ci` the extra choices as parameters, or set them after it; don't change any existing
pipeline). When `look.alpha` is 0 nothing is built at index 7 and `pip[7]` stays 0. The
`shaders=%u pipelines=%u` log counts what was built: L4 logs `shaders=6 pipelines=8`; L1–L3 and
the default still `shaders=5 pipelines=5`. The probe keeps its own five.

**D172 — FS_dither's blend path.** At the top of `main`, before the Bayer test: when
`pc.params.w > 0.5`, write `fragColor = vec4(c * pc.tint.rgb, pc.tint.a)` with `c` computed
exactly as today (same expressions, same order) and return, without the discard. Otherwise the
shader runs exactly as today. Keep the file's existing structure; the change is that branch only.

**D173 — draw order, and the debug plants.** In `draw_one`, a `PIPE_DITHER` draw binds
`PIPE_ALPHA` and pushes `params[3] = 1.0` when `r.look.alpha` and not `r.plant_alpha_off`;
everything else binds and pushes exactly as today. In `r_draw`, when `r.look.alpha` and not
`r.plant_alpha_off`: first every non-UI draw that is not `PIPE_DITHER`, in scene order, then every
`PIPE_DITHER` draw, in scene order; otherwise today's single loop. Two debug-only options in
`main.cpp`, parsed and refused like `--plant-key-off` (release builds refuse them with usage, rc
2; both need a profile with `TRANSP ALPHA`, else usage, rc 2):
- `--plant-alpha-off`: `r_set_alpha_off(*r, true)`; the renderer then draws exactly as M3j does
  (PIPE_DITHER, its discard, scene order), even though pipeline 7 exists.
- `--plant-alpha V` (V a decimal in 0..1, else usage, rc 2): `r_set_alpha_override(*r, V)`; every
  `PIPE_DITHER` draw then pushes `tint.a = V` instead of its own alpha, on either path.
`RendCtx` gains `bool plant_alpha_off; float plant_alpha;` (with `plant_alpha < 0` meaning unset)
next to `plant_key_off`; both are set only by these two calls.

**D174 — tests and render gates.**

- Append to `tests/t-look.cpp`, after every existing check: `look_alpha_blend` is true for the
  parsed l4 profile and false for l1, l2, l3; and true/false for in-memory copies of l4 with
  `transp` set to `LOOK_TR_ALPHA`/`LOOK_TR_DITHER`. No new HASH line.
- Render gates (scripts under `build/m3k/`; every run with the lavapipe `VK_DRIVER_FILES`,
  `--headless --frames 300 --dump 0,150,299`; the plant runs use `build/linux-debug/kitty`):
  - **Unchanged levels (S-ab):** default, `--look l1`, `l2` and `l3` frames match the facts'
    prefixes exactly; each log reads `shaders=5 pipelines=5` and `alpha=0`.
  - **Old path intact (S-off):** debug `--look l4 --plant-alpha-off` frames match M3j's L4
    prefixes `82a850a12b7a317e 9e2e1ac909517f99 d74dafdf4eb317fa` exactly.
  - **L4 blends (S-alpha):** `--look l4` (release) frames are 640x512, `validation_messages=0`, log
    `shaders=6 pipelines=8` and `alpha=1`, two runs byte-identical, every frame differs from M3j's
    L4 prefixes. The debug build gives the same three prefixes. Save `frame_150` of L4 and of
    the `--plant-alpha-off` run as PNG under `build/m3k/png/`.
  - **Full alpha is opaque (S-one):** debug `--look l4 --plant-alpha 1` equals debug
    `--look l4 --plant-alpha-off --plant-alpha 1`, byte for byte, all three frames. If not,
    report the differing pixel count and largest channel difference and go on.
  - **Zero alpha is invisible (S-zero):** the same pair with `--plant-alpha 0`: byte-identical.
  - **Half is the average (S-half):** for every pixel and every channel (B, G, R) of all three
    frames, the default L4 value `m` and the S-one and S-zero values `o`, `z` satisfy
    `|m − (o + z) / 2| ≤ 1`; and at least 500 pixels of `frame_000` have `o ≠ z` (the Kitty is on
    screen). Report the count of pixels with `o ≠ z`, the largest `|m − (o + z)/2|`, and how many
    pixels differ between the default L4 frame and the S-off frame.
  - **Only the Kitty changes (S-local):** every pixel that differs between the default L4 frame
    and the S-off frame has `o ≠ z`, for all three frames. Report the counts.

## Work items

1. **W0** — script 0 (`build/m3k/s0.sh`): record HEAD and tree, check both equal the pins and that
   `git status --porcelain` is empty; build the baseline from `git archive 4ea7721` into
   `build/m3k/base/` (suites, tools) for S-hash. Write the report skeleton.
2. **W1** — the reading (at most 45 minutes); fill report section 7.
3. **W2** — D170–D173; then S-ab and S-off before anything else.
4. **W3** — S-alpha, S-one, S-zero, S-half, S-local.
5. **W4** — D174's t-look checks, the plants (in copies), S-clean, the remaining gates, the
   census, the report.

## Known-bad plants (each in its own copy under `build/m3k/plant/<name>/`, never in the live tree)

(a) depth write left on in `PIPE_ALPHA` → name the gate that catches it, or report it uncaught and
why; (b) `r_draw` keeps scene order under `look.alpha` → name the gate, or report it uncaught;
(c) FS_dither's blend path keeps the discard → S-half or S-zero FAILs: report which;
(d) `look_alpha_blend` returns true for every profile → S-ab FAILs (pipelines count) and the t-look
checks FAIL; (e) the blend factors are `ONE` / `ZERO` (no blend) → S-half FAILs.
S-canfail counts (c), (d) and (e) as required; report (a) and (b) as found.

## Acceptance gates (each output in `build/m3k/logs/<name>.out`)

| Gate | Command | PASS when |
|---|---|---|
| S0.pin | script 0 | HEAD `4ea7721`, tree `57c4f819…` recorded; tree clean at start (stops the round on FAIL) |
| S-host | `make test` | rc 0, every suite rc 0 |
| S-ubsan | `make test-ubsan` | rc 0 |
| S-lint | `build/tools/kitty-lint src` (after `make tools`) | rc 0 |
| S-engine | `make shaders linux linux-debug` | rc 0; `build/spv/FS_dither.spv` passed `spirv-val` |
| S-shaders | `ls shaders` | still exactly six files |
| S-hash | HASH lines of the nine suites above, and `make replays` | the HASH lines byte-identical to `build/m3k/base/`, and `git status --porcelain tests/replays` empty after `make replays` |
| S-rooms | `tests/rooms/check.sh` | `CENSUS rooms pass=45 fails=0 blocked=0`, `ROOMS PASS` |
| S-look | `build/tests/t-look`, run twice | rc 0, `fails=0`, more checks than 1022, the four `HASH look.*` lines unchanged, both runs byte-identical |
| S-ab, S-off, S-alpha, S-one, S-zero, S-half, S-local | D174 | as specified |
| S-refuse | release `--look l4 --plant-alpha-off`, release `--look l4 --plant-alpha 0.5`, debug `--look l3 --plant-alpha-off`, debug `--look l4 --plant-alpha 2` | each rc 2 |
| S-canfail | plants (c), (d), (e) | each FAILs its gate; (a), (b) reported as found |
| S-clean | `git diff --stat` before and after the plants | identical, and no plant edit in the live tree |
| S-aros | `. Docs/Development/aros-env.sh && make aros aros-m2 aros-m3a aros-m4a aros-m3d aros-m3e aros-m3f` | `make aros` rc 0; six `PASS` lines; every `aros-gates:` line at `und=0 r12=0` |
| S-v4a | `bash ~/Work/projects/Vulkan4Aros/scripts/aros_audit.sh` (read-only; temp files only under /tmp) | runs to its summary line with 0 errors; if it can't run in the sandbox: BLOCKED with the reason, never PASS |

If lavapipe can't run in the sandbox, the render gates and the render plants are BLOCKED with the
error line; everything else still runs.

`build/m3k/census.txt` lists one line per gate (the latest run only) and ends
`CENSUS chain ok gates=<n> pass=<n> fails=<n> blocked=<n>`.

## Report (`build/m3k/report.md`)

1. The census, copied from `census.txt`.
2. FAIL and BLOCKED gate lines, copied, nothing appended.
3. D170–D174 as implemented, one line each with file paths; line counts changed per file; the
   FS_dither branch; the logged counts for L1–L3 and L4.
4. Each plant: what it changes, the gate it breaks, the FAIL line (or why it is uncaught).
5. Files changed, from `git status --porcelain`, and the full `git diff --stat`.
6. Departures from this prompt: each one, or "none".
7. Reading and research (at most 40 lines): each skill read, each wiki article read (both wikis,
   including what the Vulkan4AROS wiki says about colour blending in its ICD), each design source,
   web page or file relied on, with the fact it gave.

## Stop conditions

Stop the round and report when: script 0 fails; any step would need something outside the
authorization block; S-hash, S-ab or S-off shows any change; or a test exposes a defect in
existing `src/`: keep the test, mark FAIL, report the line; don't fix it.
