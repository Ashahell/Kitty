# M3g dispatch prompt: the renderer takes its internal size from a look profile

> Source: Docs/Development/dispatch/m3g_look_render_size_opencode_prompt.md (gitignored; this is the committed copy), dispatched in the Claude Code session
> Collected: 2026-12-16
> Published: 2026-12-16

On 2026-12-16 the owner asked to "dispatch the next most logical task to Opencode, same rules".
After M3f the renderer still drew at a hard-coded 320x256; M3g was chosen as E3's first renderer
slice (the L4 test room needs it): load a compiled profile and render at its baseline size with
its upscale rule, shaders unchanged.

Launch: tools/h2/h2_dispatch_launch.sh with --out build/m3g-run, model
nvidia/stepfun-ai/step-5-preview, ref b2a1ced62169459e0affaa93810bc8aacc49d7ce, harvest
build/m3g. Baselines measured before the dispatch at `b2a1ced` (code identical to `2d408ca`):
make test rc 0 with 18 suites; a headless lavapipe run
(`VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.json`, 300 frames) gave `validation_messages=0`
and three 327680-byte frames, byte-identical on two runs, sha256 prefixes `878c26097f01fc0c`,
`43998564db836431`, `1934b465645ac710`; the Vulkan4AROS audit at `84eee808`:
`Audit complete: 0 error(s), 0 warning(s)`.

The prompt as dispatched:

# opencode prompt — Kitty: Core Awakening, **M3g** (host only: the renderer takes its internal size from a look profile) (2026-12-16)

## Owner authorization (read first — opencode never edits this block)

    PHASE: M3g (host only). The owner asked on 2026-12-16 for "the next most logical task". M3f
           (2d408ca) made look profiles data: four .klook files, a host parser, look_resolve. The
           renderer still draws at a hard-coded 320x256 (render_frame.cpp, render_init.cpp,
           render_internal.h). M3g is the first renderer slice of art bible E3: the engine reads a
           compiled look profile and renders the existing M0 scene at the profile's baseline
           internal size with its upscale rule. No new shader, no palette or shading change, no
           MSAA, no enhanced-tier target: those are later rounds. The L4 test room needs this.
    BOOTS GRANTED: 0
    LANE: none. Nothing in this round starts an AROS guest, writes to ~/Work/lanes/, or talks to a
           spike server.
    GPU: host lavapipe only, always selected with
           VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.json on every command that creates a
           Vulkan instance. Never run anything on the NVIDIA or the AMD (RADV) driver; never
           unset or widen VK_DRIVER_FILES. If lavapipe can't run in the sandbox, the render gates
           are BLOCKED (never PASS) and the rest of the round goes on.
    WRITE: ~/Work/Kitty/ — the repo at HEAD b2a1ced (tree hash pinned in script 0), only:
           src/render/render_frame.cpp, src/render/render_init.cpp, src/render/render_internal.h,
           src/app/main.cpp (the D151/D152 changes only); src/include/look.h and src/look/look.cpp
           (additive: the D150 functions); tests/t-look.cpp (additive: new checks after the
           existing ones, no existing check or HASH line changed); new files tools/kitty-look.cpp,
           everything under tests/look/bin-bad/; and the Makefile (additive only: kitty-look in
           TOOLS, the build/look/*.lookbin rule, no existing rule changed except appending to a
           list).
           Every other file this round writes goes under build/m3g/ (reports, logs, scratch,
           frames, plants).
    DO NOT EDIT: everything else, in particular shaders/, src/render/selftest.*, src/render/tier.*,
           src/render/vk_ctx.*, src/render/render_util.*, src/app/m0_scene.cpp, src/sim/,
           src/include/ (except look.h), src/platform/, tools/look_parse.*, data/look/*.klook,
           every existing test and fixture directory (tests/rooms/, tests/replays/, tests/look/bad/,
           tests/look/good/, tests/golden/, tests/aros/, tests/m2/, …), every other existing file
           in tools/, ~/Work/Kitty/Docs/, ~/Work/Kitty/llm-wiki/, README.md, LICENSE, every
           existing build/<round>/ directory.
    BUILDS: host g++ through the repo Makefile. The AROS cross-build only through the Makefile, with
           the toolchain from the environment (`. Docs/Development/aros-env.sh`); compile and link
           only, never run on a guest.
    RUN: the repo's binaries and tests; build/linux/kitty only with --headless and the lavapipe
           VK_DRIVER_FILES above; the gates below exactly as specified; read-only shell commands;
           the Vulkan4AROS audit script (S-v4a) exactly as specified.
    VULKAN4AROS REPO, ~/Work/aros-up/, ~/Work/Opencode/, ~/.claude/: READ-ONLY.
    GIT: read-only (status, log, show, diff, rev-parse, ls-files, archive into build/m3g/). No
           commit, reset, checkout, restore, switch, branch, stash, tag, merge, rebase, push, or
           anything that moves HEAD, the index or a ref, for any reason. The owner commits after
           review.
    PACKAGES: install nothing. WEB: read-only research allowed; post nothing, download no binaries.

Don't ask for, infer, widen or grant any authorization yourself. If the work seems to need
something outside this block, stop that item, mark it FAIL or BLOCKED, and list it in the report.

## Time budget (read this)

Harness2 stops the run at 3 hours. In W0 write `build/m3g/report.md` as a skeleton with all seven
section headings, and fill each section the moment its material exists. Write each gate's census
line into `build/m3g/census.txt` as soon as the gate finishes. Don't re-run a passing gate without
a reason. A lavapipe run of 300 frames takes seconds; don't loop renders needlessly.

## Required reading and tools (before any edit; list each in report section 7)

1. **Skills.** Read and follow every relevant skill in `~/.claude/skills/`, at least:
   `karpathy-guidelines/SKILL.md` (small, surgical changes, verifiable criteria),
   `karpathy-llm-wiki/SKILL.md` (how to query the wikis), `aros-development/SKILL.md` (the AROS
   cross-build gates, "verify before you claim") and `aros-audit/SKILL.md` (S-v4a). If your client
   loads skills itself, use it; otherwise read the files.
2. **The Kitty llm-wiki** (`llm-wiki/` in the repo, read-only): start at `wiki/index.md`; read at
   least `wiki/engine/renderer.md` (pipelines created at startup, the blit, golden images and why
   the stored goldens are BLOCKED), `wiki/game-design/art-bible.md` (look levels, E3),
   `wiki/process/m3-implementation.md` (M3f) and `wiki/process/opencode-dispatch-lessons.md`. Read
   the raw art bible `raw/game-design/2026-10-31-art-bible-v2a.md` §2.1 (internal resolution,
   pixel aspect, "Upscale to window") and §11 E3, and `tests/golden/README.md`. Full-text search
   `wiki/` and `raw/` for `look level`, `internal res`, `upscale`, `non-square`, `blit`, `E3`.
3. **The Vulkan4AROS llm-wiki** (`~/Work/projects/Vulkan4Aros/llm-wiki/`, read-only): start at
   `index.md`; consult it for the AROS build facts the S-aros gate relies on (r12, ET_REL, und=0,
   `-ffixed-r12`) and for what upstream lavapipe on AROS supports for `vkCmdBlitImage` filters
   (`VK_FILTER_LINEAR` on `B8G8R8A8_UNORM`). Where it and this prompt disagree, stop and report.
4. **The code you build on**: `src/include/look.h`, `src/look/look.cpp`, `tools/look_parse.cpp`,
   `tests/t-look.cpp` (M3f); `src/render/render_internal.h` (`u8 pixels[320 * 256 * 4]`, `rmap`),
   `src/render/render_init.cpp` (the 320/256 images, render pass, readback buffer, pipelines),
   `src/render/render_frame.cpp` (render area, the integer-scale blit at about line 155, the
   readback copy); `src/app/main.cpp` (`parse_args`, `--dump`, `--out`); and a compiled-data tool
   in the house style to copy (`tools/kitty-cc.cpp`, the room compiler that
   `tests/m2/gen_replays.sh` uses to write the replay `.bin` files).
5. **Internet research only where the wikis and sources fall short** (for example, Vulkan
   `vkCmdBlitImage` filter rules, or letterboxing a non-square-pixel image). Cite each fact you
   rely on (file:line or URL).
6. **The Vulkan4AROS audit script** (gate S-v4a below).

## What this task is

The renderer draws the M0 scene at a fixed 320x256 (L1) and integer-blits it to the window. Art
bible §2.1 gives each look level a baseline internal resolution (L1 320x256, L2 640x256 with
pixels twice as tall, L3 and L4 640x512) and an upscale rule (integer nearest on L1–L3, linear on
L4). M3f's `look_resolve` already computes the target. The projection is in clip space (`ubo.vp`)
and the viewport takes its size from `rv_create_pipelines(r, w, h)`, so a larger internal size
frames the same scene.

M3g lets the engine load a compiled profile and use its baseline target: internal image size,
render area, viewport, readback size, and the blit's scale and filter. With no profile given the
engine behaves exactly as today, byte for byte. Shaders, palette, dither and shading don't change,
so an L4 frame still looks like L1 drawn larger; the true-colour path is a later round.

The runtime doesn't parse text (M3f: `look_parse` is a host tool). Profiles reach the engine the
way rooms do: a host tool compiles `.klook` to a small binary, and the engine validates it.

## Verified facts (measured 2026-12-16 — don't re-derive, don't contradict)

| Fact | Measured |
|---|---|
| Repo | `~/Work/Kitty`, `main` at `b2a1ced` (tree `30539e83`), clean. Code identical to `2d408ca` (M3f); only `llm-wiki/` changed since. |
| Host gates at HEAD | `make test` rc 0 (18 suites, `t-look checks=353 fails=0`); `make test-ubsan` rc 0; `build/tools/kitty-lint src` rc 0; `tests/rooms/check.sh`: `CENSUS rooms pass=45 fails=0 blocked=0`; `make linux` and `make linux-debug` rc 0; 68 HASH lines in t-sim … t-seq plus 4 `HASH look.*`. |
| Headless lavapipe | `VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.json build/linux/kitty --headless --frames 300 --dump 0,150,299 --out DIR` → rc 0, `shaders=5 pipelines=5`, `room_tris=3168 kitty_tris=648 kitties=6`, `frames=300`, `validation_messages=0`; three `frame_NNN.bgra` of 327680 bytes (320x256x4). Two runs byte-identical. sha256 prefixes: `frame_000` `878c26097f01fc0c`, `frame_150` `43998564db836431`, `frame_299` `1934b465645ac710`. System Mesa 26.3.1 lavapipe: not the D7 pin, so frames are only compared on this machine, never stored as goldens. |
| 320x256 literals | `render_internal.h:104` `u8 pixels[320 * 256 * 4]`; `render_frame.cpp:96-97` render area, `:161-173` blit, `:197-198` readback region, `:244` memcpy; `render_init.cpp:181-187` extent fallback, `:1270-1273` colour and depth images, `:1290` render pass, `:1332` readback buffer, `:1395` pipelines; `main.cpp:74` dump size. `selftest` renders its own 64x64 probe and is out of scope. |
| Engine builds | `ENGINE_SRC` finds every `src/*.cpp`; `src/look/` already has engine object rules in all four variants (M3f). |
| AROS build | `. Docs/Development/aros-env.sh`; `make aros` rc 0 at `und=0 r12=0`; `make aros-m2 aros-m3a aros-m4a aros-m3d aros-m3e aros-m3f` → six `PASS` lines. |
| Vulkan4AROS audit baseline | `bash ~/Work/projects/Vulkan4Aros/scripts/aros_audit.sh` at `84eee808`: rc 0, `Audit complete: 0 error(s), 0 warning(s)`. The sandbox denies `cd` into that directory; M3e and M3f ran it by full path. If it can't run, the gate is BLOCKED. |

## Design deltas (D150–D154 are new — implement exactly; list them in the report)

**D150 — the compiled profile.** In `src/look/look.cpp` (declared in `look.h`), no stdio, no
allocation:

- `bool look_check(const LookProfile&)`: every range D145 enforces and every D145 cross-field rule,
  applied to the values (so a hand-built or decoded profile meets the same rules as a parsed one).
- `u32 look_encode(const LookProfile&, u8* out, u32 cap)` and
  `bool look_decode(const u8* in, u32 n, LookProfile* out)`: a fixed little-endian record —
  magic `KLOK`, `u32` version 1, the fields in `look_hash`'s order (each `u32`, the name as its 16
  NUL-padded bytes), then the FNV-1a 64 of all preceding bytes as a little-endian `u64`. Encode
  returns the byte count (0 if `cap` is too small or the profile fails `look_check`). Decode
  refuses (false, `*out` zeroed): a wrong size, magic or version, a checksum mismatch, a name not
  NUL-padded or not `[A-Za-z0-9_]`, and anything failing `look_check`. Write bytes one at a time
  with shifts; never `memcpy` a struct.

`tools/kitty-look.cpp`: `kitty-look IN.klook OUT.lookbin` parses with `look_parse_file`, encodes,
writes with `pl_write_file`; rc 0 on success, rc 1 with the parser's Guru line otherwise. The
Makefile builds `build/look/l1.lookbin` … `l4.lookbin` from `data/look/*.klook`, and `make linux`
depends on them.

**D151 — the renderer's look target.** A `RenderLook { u32 w, h; u32 pw, ph; u8 linear; }` given
to renderer init (the baseline target of the loaded profile, with its pixel aspect). The default,
used when no profile is given, is exactly `{320, 256, 1, 1, 0}`. Replace every 320/256 literal
listed in the facts with the target's `w`/`h`: the colour and depth images, render pass, render
area, viewport (`rv_create_pipelines`), readback buffer and region, and the dump size. `pixels`
becomes a buffer for the largest baseline target, 640x512 (refuse a larger target at init with a
log line and a failed init, never a silent clamp). The blit:

- nearest (`linear == 0`): the displayed size is `look_resolve`'s (`disp_w = w*pw/m`,
  `disp_h = h*ph/m`, `m = min(pw, ph)`); scale `k = max(1, min(win_w/disp_w, win_h/disp_h))`;
  the destination rectangle is `k*disp_w` by `k*disp_h`, centred; `VK_FILTER_NEAREST`;
- linear: the largest centred rectangle with the displayed aspect `disp_w:disp_h` that fits the
  window (integer arithmetic, rounding down); `VK_FILTER_LINEAR`.

With the default target this must give exactly today's rectangle and filter. The NVK tier uses the
same baseline target this round (the enhanced target, `RES ENH WINDOW` and MSAA are later rounds;
say so in a comment at the one place that picks the target).

**D152 — the engine option.** `kitty --look FILE` (any mode that renders): read the file with
`pl_read_file`, `look_decode` it, take `look_resolve(profile, LOOK_BASE, …)`'s `w, h` with the
profile's `pix_pw, pix_ph` and `upscale` as the `RenderLook`. A file that can't be read or decoded
logs one line and exits rc 2 before Vulkan starts. Without `--look` nothing changes. At startup
log one line `look=<level> internal=<w>x<h> pixel=<pw>:<ph> upscale=<nearest|linear>` (with
`look=0` for the default). Add `--look FILE` to `usage()`.

**D153 — tests.** Append to `tests/t-look.cpp`, after every existing check (no existing check or
HASH line changes): each shipped profile passes `look_check` and survives encode → decode equal
field for field and with the same `look_hash`; one `look_check` failure per D145 cross-field rule
and per range (mutate a copy of a shipped profile); `look_decode` refuses each of: truncated by one
byte, one extra byte, bad magic, version 2, a flipped checksum bit, a flipped field bit (checksum
recomputed so only `look_check` catches it, e.g. `aa_base = MSAA4`), a name with a space; and
encode refuses a `cap` one byte short. `tests/look/bin-bad/` holds the refused byte files the test
reads (or the test builds them in memory: say which). No new HASH line.

**D154 — render gates on lavapipe** (scripts under `build/m3g/`; every run with the lavapipe
`VK_DRIVER_FILES`, `--headless --frames 300 --dump 0,150,299`):

- **A/B default:** build `build/m3g/base/` from `git archive b2a1ced`; its frames and the new
  build's frames with no `--look` are byte-identical (all three), and match the sha256 prefixes in
  the facts.
- **L1 profile:** `--look build/look/l1.lookbin` frames are byte-identical to the default's.
- **L2, L3, L4:** each runs rc 0 with `validation_messages=0`; frame files are exactly
  640x256x4, 640x512x4, 640x512x4 bytes; two runs byte-identical; the log line shows the profile.
- **Coverage:** for L2, L3, L4, the mask "pixel differs from the clear colour" (find the clear
  colour in the code and report it), sampled at the L1 pixel centres (L2: x*2, y; L3/L4: x*2,
  y*2), agrees with L1's mask on at least 95% of L1's pixels in every dumped frame; report each
  measured percentage.
- **Blit rectangles:** a table in the report, worked out by hand, of the destination rectangle for
  default, L1, L2, L3 (nearest) and L4 (linear) at window sizes 1280x1024 and 1920x1080, and a
  unit check of the same numbers: put the rectangle arithmetic in one small pure function in
  `look.cpp` (`look_blit_rect`, declared in `look.h`) that render_frame.cpp calls, and check it in
  `t-look`.

## Work items

1. **W0** — script 0 (`build/m3g/s0.sh`): record HEAD and tree, check both equal the pins and that
   `git status --porcelain` is empty; build `build/m3g/base/` from `git archive b2a1ced` (suites,
   tools, `make linux`) for the S-hash and A/B baselines; render the base frames. Write the report
   skeleton.
2. **W1** — the reading, with notes for report section 7.
3. **W2** — D150 and `kitty-look`, with the D153 tests.
4. **W3** — D151 and D152, and `look_blit_rect`.
5. **W4** — D154, the plants, the gates, the census, the report.

## Known-bad plants (under `build/m3g/plant/`, applied to a copy, never left in the tree)

(a) `look_decode` skips the checksum → `t-look` FAILs; (b) `look_check` drops the "AA on the
baseline" rule → `t-look` FAILs; (c) the readback copy keeps 320x256 while the image is the
profile's size → the L3 frame-size or coverage gate FAILs; (d) the nearest blit ignores the pixel
aspect → `t-look`'s `look_blit_rect` check FAILs; (e) the default target becomes 321x256 → the A/B
gate FAILs.

## Acceptance gates (each output in `build/m3g/logs/<name>.out`)

| Gate | Command | PASS when |
|---|---|---|
| S0.pin | script 0 | HEAD `b2a1ced`, tree `30539e83…` recorded; tree clean at start (stops the round on FAIL) |
| S-host | `make test` | rc 0, every suite rc 0 |
| S-ubsan | `make test-ubsan` | rc 0 |
| S-lint | `build/tools/kitty-lint src` (after `make tools`) | rc 0 |
| S-engine | `make linux` and `make linux-debug` | both rc 0; `build/look/l1.lookbin` … `l4.lookbin` exist |
| S-hash | HASH lines of `t-sim`, `t-snapshot`, `t-input`, `t-level`, `t-flowfield`, `t-session`, `t-hub`, `t-seq`, `t-look`, and `make replays` output | byte-identical to `build/m3g/base/`; any change is a FAIL |
| S-rooms | `tests/rooms/check.sh` | `CENSUS rooms pass=45 fails=0 blocked=0`, `ROOMS PASS` |
| S-look | `build/tests/t-look`, run twice | rc 0, `fails=0`, more checks than 353, the four `HASH look.*` lines unchanged, both runs byte-identical |
| S-ab | D154 A/B default and L1 profile | all six comparisons byte-identical; the default frames match the facts' sha256 prefixes |
| S-levels | D154 L2, L3, L4 | rc 0, `validation_messages=0`, exact frame sizes, two runs identical, the log line |
| S-coverage | D154 coverage | every measured agreement ≥ 95%, each percentage in the report |
| S-blit | `look_blit_rect` checks in `t-look` and the report table | pass, and the table's numbers equal the checks' constants |
| S-canfail | each plant | every plant FAILs its gate; the count equals the number of plants (5) |
| S-aros | `. Docs/Development/aros-env.sh && make aros aros-m2 aros-m3a aros-m4a aros-m3d aros-m3e aros-m3f` | `make aros` rc 0; six `PASS` lines; every `aros-gates:` line at `und=0 r12=0` |
| S-v4a | `bash ~/Work/projects/Vulkan4Aros/scripts/aros_audit.sh` (read-only; temp files only under /tmp) | runs to its summary line and reads `0 error(s), 0 warning(s)`, or its ERROR lines are only environment errors that also appear at `84eee808` on a re-run (say which); if it can't run in the sandbox: BLOCKED with the reason, never PASS |

If lavapipe can't run in the sandbox, S-ab, S-levels, S-coverage and plants (c) and (e) are
BLOCKED with the error line; everything else still runs.

`build/m3g/census.txt` lists every gate line verbatim and ends
`CENSUS chain ok gates=<n> pass=<n> fails=<n> blocked=<n>`.

## Report (`build/m3g/report.md`)

1. The census, copied from `census.txt`.
2. FAIL and BLOCKED gate lines, copied, nothing appended.
3. D150–D154 as implemented, one line each with file paths; line counts changed per file; the
   `.lookbin` byte layout; the clear colour; the coverage percentages; the blit table.
4. Each plant: what it changes, the gate it breaks, the FAIL line.
5. Files changed, from `git status --porcelain`, and the full `git diff --stat`.
6. Departures from this prompt: each one, or "none".
7. Reading and research: each skill read, each wiki article read (both wikis), each design source,
   web page or file relied on, with the fact it gave.

## Stop conditions

Stop the round and report when: script 0 fails; any step would need something outside the
authorization block; S-hash or the A/B default shows any change; or a test exposes a defect in
existing `src/`: keep the test, mark FAIL, report the line; don't fix it.
