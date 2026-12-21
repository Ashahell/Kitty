# M3r dispatch prompt: the boot splash in the engine

> Source: Docs/Development/dispatch/m3r_boot_splash_opencode_prompt.md (gitignored; this is the committed copy), dispatched in the Claude Code session
> Collected: 2026-12-21
> Published: 2026-12-21

On 2026-12-21 the owner asked to "dispatch the next most logical task to Opencode, use harness2
and the most suitable free nvidia model. same rules". The splash art was approved that day in
every era (Kathy, Kitty's ancestor), but the engine could not show it. M3r was chosen as that
step: the art tool packs each era into a `.ksplash` file (PackBits, as in IFF ILBM ByteRun1;
L1-L3 indexed, L4 direct RGB) in `data/splash/` with a manifest of FNV-1a 64 hashes (D205); a
pure decoder `splash_decode` (D206); `r_splash_upload` and `r_splash_draw` with no new shader or
pipeline (D207); a `--splash FILE` option that shows the splash for 120 headless frames, or until
fire, Return or 10 seconds windowed, with the simulation paused (D208); and a host test t-splash
(D209). M3o, M3p and M3q were already taken, so the round is M3r.

Launch: tools/h2/h2_dispatch_launch.sh with --out build/m3r-run, model
nvidia/stepfun-ai/step-5-preview (the free NVIDIA model with the best record here: it delivered
M3n; `nvidia/qwen/qwen4-35b-a3b` was unavailable and `nemotron-3.5-lightning-30b-a3b` delivered
broken work on 2026-12-18), ref a49787fea03928b18499bcc6c3ed550f0830fd07, harvest build/m3r.

Baselines measured before the dispatch at `a49787f` (tree `2e05a21f`), headless lavapipe, all
`validation_messages=0`, sha256 prefixes of frames 0, 30, 150, 299:

- default and l1 `878c26097f01fc0c 107a3610eb71819a 43998564db836431 1934b465645ac710`, `pipelines=6`;
- l2 `065f3cd24f9a2a2f c8bdf25007f981d7 8608a5863ea0ab71 518750d00e29423f`;
- l3 `72fe0b5591da7515 d4941ab1666b3e65 9aa1315f47d42c19 ec06216575e53654`;
- l4 `45a3ed6eb43ad9b2 76e5c662f83391ea 7707180b160f4151 035beb07d58bb88a`, `pipelines=10`.

`make test` rc 0 with 19 suites; `CENSUS rooms pass=63 fails=0 blocked=0`, `ROOMS PASS`; six AROS
targets PASS. The Vulkan4AROS audit at `527ea2b8`: `Audit complete: 0 error(s), 0 warning(s)`.
The approved L1 image is regenerated from `tools/art/splash_l1.py` for `--check-l1` (byte-identical
to the approved image), because `build/` is not in git.

## The prompt as dispatched

# opencode prompt — Kitty: Core Awakening, **M3r** (host only: the boot splash in the engine — the `.ksplash` asset, its decoder, a full-screen splash draw and a `--splash` option) (2026-12-21)

## Owner authorization (read first — opencode never edits this block)

    PHASE: M3r (host only). On 2026-12-21 the owner approved the L1 boot splash and asked for a
           version in every era; the character is Kathy, Kitty's ancestor. The art exists as
           four images made by tools/art/splash_eras.py (L1 320x256 4 colours, L2 640x256 16
           colours, L3 640x512 24-colour palette, L4 640x512 true colour). The engine cannot
           show them yet. M3r packs the four images into an engine asset, decodes it, draws it
           full screen, and adds a `--splash FILE` option that shows it before the game, with
           the simulation paused. Without `--splash` every existing frame and hash stays
           byte-identical.
    BOOTS GRANTED: 0
    LANE: none. Nothing in this round starts an AROS guest, writes to ~/Work/lanes/, or talks to a
           spike server.
    GPU: host lavapipe only, always selected with
           VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.json on every command that creates a
           Vulkan instance. Never run anything on the NVIDIA or the AMD (RADV) driver; never
           unset or widen VK_DRIVER_FILES. If lavapipe can't run in the sandbox, the render gates
           are BLOCKED (never PASS) and the rest of the round goes on.
    WRITE: ~/Work/Kitty/ — the repo at HEAD a49787f (tree hash pinned in script 0), only:
           tools/art/splash_eras.py (additive only: the `--pack DIR` option, D205; nothing that
           changes the images it already writes); data/splash/l1.ksplash, l2.ksplash,
           l3.ksplash, l4.ksplash and data/splash/manifest.txt (new, D205);
           src/include/splash.h and src/ui/splash.cpp (new, D206); src/render/render_init.cpp,
           src/render/render_frame.cpp, src/render/render_internal.h and
           src/include/render_types.h (additive only, D207); src/app/main.cpp (D208);
           tests/t-splash.cpp (new, D209); Makefile (additive only: object rules for
           splash.cpp in the linux, linux-debug and aros builds, the t-splash target, and
           t-splash in TESTS, `test` and `test-ubsan`). Every other file this round writes goes
           under build/m3r/ (reports, logs, frames, plants, scratch).
    DO NOT EDIT: everything else, in particular shaders/, src/sim/, src/platform/, src/look/,
           src/settings/, src/ui/menu.*, src/ui/font.*, data/look/, tools/art/splash_l1.py,
           every existing test and fixture directory (tests/t-*.cpp other than the new
           t-splash.cpp, tests/rooms/, tests/rooms-pending/, tests/replays/, tests/look/,
           tests/pal/, tests/perf/, tests/golden/, tests/aros/, tests/m2/, …),
           ~/Work/Kitty/Docs/, ~/Work/Kitty/llm-wiki/, README.md, LICENSE, every existing
           build/<round>/ directory.
    BUILDS: host g++ through the repo Makefile. The AROS cross-build only through the Makefile, with
           the toolchain from the environment (`. Docs/Development/aros-env.sh`); compile and link
           only, never run on a guest.
    RUN: the repo's binaries and tests; build/linux/kitty and build/linux-debug/kitty only with
           --headless and the lavapipe VK_DRIVER_FILES above; `python3 tools/art/splash_eras.py` and
           `python3 tools/art/splash_l1.py` (they need Pillow and NumPy, which the host has: PIL 13.0.0, numpy 2.5.5; install
           nothing); the gates below exactly as specified; read-only shell commands; small
           analysis scripts you write under build/m3r/ (Python 3 standard library only, run with
           `python3 -I`); the Vulkan4AROS audit script (S-v4a) exactly as specified.
    VULKAN4AROS REPO, ~/Work/aros-up/, ~/Work/Opencode/, ~/.claude/: READ-ONLY.
    GIT: read-only (status, log, show, diff, rev-parse, ls-files, archive into build/m3r/). No
           commit, reset, checkout, restore, switch, branch, stash, tag, merge, rebase, push, or
           anything that moves HEAD, the index or a ref, for any reason. The owner commits after
           review.
    PACKAGES: install nothing. WEB: read-only research allowed; post nothing, download no binaries.

Don't ask for, infer, widen or grant any authorization yourself. If the work seems to need
something outside this block, stop that item, mark it FAIL or BLOCKED, and list it in the report.

## Time budget (read this first)

Harness2 stops the run at 3 hours. Earlier rounds of this size finished; one died on a connection
error with nothing written down. So:

- In W0, write `build/m3r/report.md` as a skeleton with all seven section headings. Fill section 7
  (reading) right after W1 in at most 40 lines, then fill every other section the moment its
  material exists. **Keep the reading short: at most 45 minutes before the first edit.**
- Write each gate's census line into `build/m3r/census.txt` as soon as the gate finishes. When a
  gate is re-run, **replace** its line; never leave an old FAIL next to a new PASS.
- Compare HASH lines and replay hashes only, never make's `Entering directory` lines or paths.
- **Plants run only in a copy** (`build/m3r/plant/<name>/`, made with `git archive` or `cp -a`
  of the tree), never in the live tree. After the plants, run `git diff --stat` and
  `git status --porcelain` on the live tree and compare them with what you had before the
  plants; they must be identical (gate S-clean).
- **Every engine run sets its settings explicitly**: start each command with
  `env -u KITTY_FOG -u KITTY_POINTLIGHTS -u KITTY_RESOLUTION`, so nothing inherited leaks in.
- Write no backup or scratch file outside `build/m3r/` (no `*.bak`, no debug sources in `src/`).
  Edit the Makefile with small, exact, additive edits and check `git diff Makefile` shows only
  additions.
- Order: D205 and its gate, then D206 and D209 (host test), then D207 and D208 (render), then
  the plants, S-clean, AROS and the audit, then the census line and the report.

## Required reading and tools (before any edit; list each in report section 7)

1. **Skills.** Read and follow every relevant skill in `~/.claude/skills/`, at least:
   `karpathy-guidelines/SKILL.md`, `karpathy-llm-wiki/SKILL.md` (how to query the wikis),
   `aros-development/SKILL.md` (the AROS cross-build gates; no large stack buffers on AROS) and
   `aros-audit/SKILL.md` (S-v4a). If your client loads skills itself, use it; otherwise read the
   files.
2. **The Kitty llm-wiki** (`llm-wiki/` in the repo, read-only): start at `wiki/index.md`; read
   `wiki/game-design/art-bible.md` (the splash and Kathy paragraphs at the end of its character
   section), the M3n, M3o and M3q sections of `wiki/process/m3-implementation.md`, and
   `wiki/process/opencode-dispatch-lessons.md`. Read the raw records
   `raw/game-design/2026-12-21-splash-every-era.md` and
   `raw/game-design/2026-12-21-kathy-kittys-ancestor.md`; in the raw engine design
   `raw/engine-design/2026-10-30-engine-design-rev5.md`, read §4.8 (`assets/`) and the renderer
   pipeline table (`FS_tex`: nearest-filtered texture × vertex colour; at most 6 shaders); in
   the raw art bible `raw/game-design/2026-10-31-art-bible-v2a.md`, read §2.1.
3. **The Vulkan4AROS llm-wiki** (`~/Work/projects/Vulkan4Aros/llm-wiki/`, read-only): start at
   `index.md`; consult it for the AROS build facts S-aros relies on and for anything it records
   about image upload or large static buffers on AROS. Report what you used with file and line,
   or say it records nothing relevant. Where it and this prompt disagree, stop and report.
4. **The code you build on**: `tools/art/splash_eras.py` (`render_l1..render_l4`, `main`, the
   `--check-l1` option); `src/render/render_init.cpp` (`upload_texture`, the font atlas upload
   `font_upload_fn` and `g_font_atlas` — a static buffer because the AROS stack is 256 KiB — the
   descriptor set layout and the pipelines); `src/render/render_frame.cpp` (`r_append_ui`,
   `r_overlay`, `draw_one`, how UI quads map `UI_W`x`UI_H` to NDC); `src/render/
   render_internal.h` (`PIPE_*`, `RDraw`, `ui_draws`); `src/include/render_types.h`;
   `src/app/main.cpp` (`parse_args`, `render_frame`, `run_frames`, `run_seconds`, how an open
   menu pauses the sim and drops due ticks, `write_frame`, `--dump`); `src/include/platform.h`
   (`pl_read_file`, `Buf`); `tests/t-look.cpp` and `tests/t-menu.cpp` (the style of a host test
   and its `check`); the Makefile's per-directory object rules for `src/ui/` (linux,
   linux-debug, aros), the t-menu target and `test-ubsan`; `tools/kitty-lint.rules`.
5. **Internet research only where the wikis and sources fall short** (for example the PackBits
   format). Cite each fact you rely on (file:line or URL).
6. **The Vulkan4AROS audit script** (gate S-v4a below).

## What this task is

- The splash images become an engine asset, `.ksplash`, packed by the art tool (D205).
- A pure decoder for it (D206).
- The renderer can draw one full-screen splash image (D207).
- `--splash FILE` shows the splash before the game, with the simulation paused (D208).
- A host test, t-splash (D209).

Nothing else changes: no shader, no new pipeline, no sim, look, settings, menu or platform change.
Without `--splash`, every run renders exactly as now.

## Verified facts (measured 2026-12-21 — don't re-derive, don't contradict)

| Fact | Measured |
|---|---|
| Repo | `~/Work/Kitty`, `main` at `a49787f` (tree `2e05a21f`), clean. |
| Host gates at HEAD | `make tools linux linux-debug shaders` rc 0; `make test` rc 0, 19 suites (… t-look, t-settings, t-menu), each `rc=0`. |
| Headless lavapipe frames | `VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.json build/linux/kitty --headless --frames 300 --dump 0,30,150,299 --out DIR [--look FILE]`, all rc 0, `validation_messages=0`. Files `DIR/frame_000.bgra` etc., raw B8G8R8A8 at the internal resolution. sha256 prefixes of `frame_000 frame_030 frame_150 frame_299`: default and `build/look/l1.lookbin`: `878c26097f01fc0c 107a3610eb71819a 43998564db836431 1934b465645ac710` (`internal=320x256`, `pipelines=6`); `l2`: `065f3cd24f9a2a2f c8bdf25007f981d7 8608a5863ea0ab71 518750d00e29423f` (`640x256`, 6); `l3`: `72fe0b5591da7515 d4941ab1666b3e65 9aa1315f47d42c19 ec06216575e53654` (`640x512`, 6); `l4`: `45a3ed6eb43ad9b2 76e5c662f83391ea 7707180b160f4151 035beb07d58bb88a` (`640x512`, `pipelines=10`). |
| Splash art | `python3 tools/art/splash_eras.py OUTDIR --check-l1 build/m3r/art/approved_l1.png` prints `L1 identical to approved: True` and writes `splash_l1.png` (320x256, palette, 4 colours), `splash_l2.png` (640x256, palette, 16), `splash_l3.png` (640x512, palette, 22 used of a 24-colour palette), `splash_l4.png` (640x512, RGB). The internal resolution of each look level equals its splash size. The owner-approved L1 image is not in git (`build/` is ignored); regenerate it from the committed approved script with `python3 tools/art/splash_l1.py build/m3r/art/approved_l1.png build/m3r/art/approved_l1_x3.png` (measured: byte-identical to the approved image) and pass that file to `--check-l1`. |
| AROS build | `. Docs/Development/aros-env.sh`; `make aros` rc 0 at `und=0 r12=0`; `make aros-m2 aros-m3a aros-m4a aros-m3d aros-m3e aros-m3f` → six `PASS` lines. |
| Vulkan4AROS audit | `bash ~/Work/projects/Vulkan4Aros/scripts/aros_audit.sh`, Vulkan4AROS at `527ea2b8`: see the S-v4a row for the baseline. The sandbox denies `cd` into that directory; run it by full path. If it can't run, the gate is BLOCKED. |

## Design deltas (D205–D209 are new — implement exactly; list them in the report)

**D205 — the `.ksplash` asset.** `tools/art/splash_eras.py` gains `--pack DIR`: after rendering,
it writes `DIR/l1.ksplash` … `DIR/l4.ksplash` and `DIR/manifest.txt`. The format, all integers
little-endian:

```
offset  size  field
0       4     magic "KSPL"
4       1     version = 1
5       1     level (1..4)
6       2     width
8       2     height
10      2     ncolours: 1..256 for an indexed image, 0 for direct RGB
12      3*n   palette, RGB bytes (n = ncolours; absent when 0)
...     4     packed length in bytes
...     ...   PackBits stream (as in IFF ILBM ByteRun1): of width*height index bytes, or of
              width*height*3 RGB bytes in row order when ncolours is 0
```

- L1–L3 are written indexed with their own palettes, L4 as direct RGB.
- `manifest.txt` has one line per file: `l<N> <width>x<height> ncolours=<n> bytes=<file size>
  fnv1a64=<16 hex digits>`, where the hash is FNV-1a 64 over the decoded image as RGBA8 bytes
  (alpha 255), row order. (FNV-1a 64: offset 0xcbf29ce484222325, prime 0x100000001b3.)
- The four files and `manifest.txt` are committed in `data/splash/` (run
  `python3 tools/art/splash_eras.py build/m3r/art --check-l1 build/m3r/art/approved_l1.png
  --pack data/splash`). Packing twice gives byte-identical files. The images the tool already wrote
  don't change.

**D206 — the decoder.** New `src/include/splash.h` and `src/ui/splash.cpp`:

```cpp
struct SplashInfo { u8 level; u16 w, h; };
// Decodes a .ksplash file held in memory into RGBA8 (row order, alpha 255) in out, which has
// room for cap bytes. Returns false, writing nothing past cap, when the data is malformed: bad
// magic or version, level outside 1..4, width or height 0 or above 640/512, w*h*4 > cap, a
// palette or packed length running past the end, a PackBits run overrunning the image, or a
// stream that ends before the image is full.
bool splash_decode(const u8* data, size_t n, SplashInfo* info, u8* out, size_t cap);
u64 splash_fnv1a64(const u8* p, size_t n);
```

- `splash.cpp` includes no platform, render or sim header, so the host test links it alone. No
  allocation, no stack buffer above 4 KiB.

**D207 — the renderer draws a splash.** Additive in `render_types.h`, `render_internal.h`,
`render_init.cpp` and `render_frame.cpp`:

```cpp
// Uploads an RGBA8 image (w x h, at most 640x512) as the splash texture; false on failure.
bool r_splash_upload(RendCtx&, const u8* rgba, u32 w, u32 h);
// In the current frame, draws the uploaded splash over the whole render target.
void r_splash_draw(RendCtx&);
```

- One new `VkImage` (with its memory, view and the descriptor it needs), created only when
  `r_splash_upload` is called; nothing is created and no frame changes when it isn't. The upload
  goes through a host-visible staging buffer like the font atlas.
- **No new shader and no new pipeline**: draw through an existing pipeline that samples a texture
  with nearest filtering (`PIPE_TEX` or `PIPE_TEXT`, or another existing one — say which and
  why). The `pipelines=` count in the log stays 6 for L1–L3 and the default, 10 for L4. The
  splash draws unlit and without fog, whatever the look.
- With the splash size equal to the internal resolution, the presented frame equals the splash
  image pixel for pixel (texel centres on pixel centres). Where sizes differ (e.g. a cut profile
  at 480x384), it scales with nearest filtering over the whole target.
- Destroyed with the rest of the renderer's resources at shutdown.

**D208 — `--splash FILE`.** In `main.cpp`:

- `--splash FILE` reads the file with `pl_read_file`, decodes it into a static RGBA buffer
  (640*512*4 bytes, static because of the AROS stack) and uploads it. A read or decode failure
  logs one line `splash_bad path=<path>` and the run goes on without a splash (rc unchanged).
- On success it logs `splash level=<n> size=<w>x<h>` once.
- While the splash shows, each frame draws only the splash (no scene, no menu) and the
  simulation does not tick, like an open menu. In `--headless` runs the splash shows for the
  first 120 frames, then the game runs exactly as it would have from tick 0. In windowed runs it
  shows until a fire or Return key press, or 10 seconds.
- So for a headless run with `--splash`, frame `i` for `i < 120` is the splash, and frame `i`
  for `i >= 120` equals frame `i - 120` of the same run without `--splash`.
- `--splash` combines with `--look`, `--frames`, `--dump`, `--out`; it is refused with the usage
  line in the cases where `--menu-open` is refused today. No other option changes.

**D209 — `tests/t-splash.cpp`.** A host test in the style of t-look (its own `check`, a final
`t-splash checks=<n> fails=<n>` line and `PASS t-splash` / `FAIL t-splash`, rc 1 on any
failure), linked with `splash.o` only (plus the test's own file reading). In `TESTS`, `test` and
`test-ubsan`. It prints one line `HASH splash.l<N> <16 hex>` per file. It checks:
- each `data/splash/l1..l4.ksplash` decodes, with the level, size and FNV-1a 64 that
  `data/splash/manifest.txt` lists;
- decoding twice gives identical bytes;
- every malformed case in D206 returns false and writes nothing past `cap` (fill a guard region
  after `cap` with a pattern and check it is untouched): a truncated file at every length from 0
  to the full size of `l1.ksplash`; bad magic; version 2; level 0 and 5; width 0; width 641;
  ncolours 3 with a pixel index 3; a PackBits literal run and a repeat run that each overrun
  the image by one byte; `cap` one byte too small.

## Work items

1. **W0** — script 0 (`build/m3r/s0.sh`): record HEAD and tree, check both equal the pins and that
   `git status --porcelain` is empty; build the baseline from `git archive a49787f` into
   `build/m3r/base/` (suites, tools) for S-hash. Write the report skeleton.
2. **W1** — the reading (at most 45 minutes); fill report section 7.
3. **W2** — D205; S-pack.
4. **W3** — D206, D209; S-host, S-splash-test.
5. **W4** — D207, D208; S-ab, S-show, S-resume, S-bad.
6. **W5** — the plants (in copies), S-clean, the remaining gates, the census, the report.

## Known-bad plants (each in its own copy under `build/m3r/plant/<name>/`, never in the live tree)

(a) the decoder skips the bound check on a PackBits repeat run → t-splash FAILs (guard region or
overrun case); (b) the palette lookup ignores ncolours (any index accepted) → t-splash FAILs;
(c) the splash draw samples with a half-texel offset → S-show FAILs; (d) the sim ticks while the
splash shows → S-resume FAILs. S-canfail counts all four as required.

## Acceptance gates (each output in `build/m3r/logs/<name>.out`)

| Gate | Command | PASS when |
|---|---|---|
| S0.pin | script 0 | HEAD `a49787f`, tree `2e05a21f…` recorded; tree clean at start (stops the round on FAIL) |
| S-pack | the pack command in D205, then again into `build/m3r/pack2/` | `L1 identical to approved: True`; the four files and `manifest.txt` in `data/splash/` and `build/m3r/pack2/` byte-identical; report each file's size |
| S-host | `make test` | rc 0, every suite rc 0, t-splash among them |
| S-ubsan | `make test-ubsan` | rc 0, t-splash among them |
| S-lint | `build/tools/kitty-lint src` (after `make tools`) | rc 0 |
| S-engine | `make shaders linux linux-debug` and the lookbins `l1..l4` | rc 0 |
| S-hash | HASH lines of every suite that printed them at HEAD, and `make replays` | byte-identical to `build/m3r/base/`, and `git status --porcelain tests/replays` empty after `make replays` |
| S-rooms | `tests/rooms/check.sh` | the same `CENSUS rooms` line as `build/m3r/base/`, and `ROOMS PASS` |
| S-splash-test | `build/tests/t-splash`, run twice | rc 0, `fails=0`, the four HASH lines equal `manifest.txt`, both runs byte-identical |
| S-ab | headless frames, no `--splash`: default and `--look build/look/l1..l4.lookbin` | each matches the facts' four prefixes exactly; `pipelines=` unchanged; `validation_messages=0` |
| S-show | headless `--frames 300 --dump 0,119 --splash data/splash/l<N>.ksplash --look build/look/l<N>.lookbin` for N = 1..4, and once with no `--look` and `l1.ksplash` | rc 0; log has `splash level=<N> size=…`; `frame_000.bgra` and `frame_119.bgra`, converted from BGRA to RGBA, equal the decoded splash byte for byte (compare with a `python3 -I` script against the RGBA that t-splash or a small decode writes under `build/m3r/`); `pipelines=` as in S-ab; `validation_messages=0`; save each `frame_000` as PNG under `build/m3r/png/` |
| S-resume | the S-show runs with `--dump 120,150,270,299` | frames 120, 150, 270 equal frames 0, 30, 150 of the S-ab run of the same look (the facts' prefixes), so the game starts at tick 0 after the splash |
| S-bad | `--splash` with a missing file, an empty file, and a copy of `l1.ksplash` with byte 0 changed, each with `--look build/look/l1.lookbin --frames 300 --dump 0,150,299` | rc 0; log has `splash_bad path=…`; frames equal the l1 S-ab prefixes (no splash, no shift) |
| S-cut | `--splash data/splash/l4.ksplash --look build/look/l4c3.lookbin --frames 130 --dump 0` | rc 0; `internal=480x384`; frame_000 is 737280 bytes, not all one colour; report its sha256 prefix |
| S-canfail | plants (a)–(d) | each FAILs its gate |
| S-clean | `git diff --stat` and `git status --porcelain` before and after the plants | identical, and no plant edit in the live tree |
| S-aros | `. Docs/Development/aros-env.sh && make aros aros-m2 aros-m3a aros-m4a aros-m3d aros-m3e aros-m3f` | `make aros` rc 0 with `splash.o` in the AROS engine; six `PASS` lines; every `aros-gates:` line at `und=0 r12=0` |
| S-v4a | `bash ~/Work/projects/Vulkan4Aros/scripts/aros_audit.sh` (read-only; temp files only under /tmp) | runs to its summary line with the same errors as BASELINE_V4A below; a new error is FAIL; if it can't run: BLOCKED with the reason, never PASS |

BASELINE_V4A (measured by Claude on 2026-12-21, Vulkan4AROS at `527ea2b8`): rc 0, `Audit complete:
0 error(s), 0 warning(s)`. S-v4a PASSes at 0 errors.

If lavapipe can't run in the sandbox, S-ab, S-show, S-resume, S-bad, S-cut and plants (c)–(d)
are BLOCKED with the error line; everything else still runs.

`build/m3r/census.txt` lists one line per gate (the latest run only) and ends
`CENSUS chain ok gates=<n> pass=<n> fails=<n> blocked=<n>`.

## Report (`build/m3r/report.md`)

1. The census, copied from `census.txt`.
2. FAIL and BLOCKED gate lines, copied, nothing appended.
3. D205–D209 as implemented, one line each with file paths; line counts changed per file; the
   pipeline the splash draws through and why; the four `.ksplash` sizes; the `splash` log lines
   of S-show and S-bad verbatim.
4. Each plant: what it changes, the gate it breaks, the FAIL line.
5. Files changed, from `git status --porcelain`, and the full `git diff --stat`.
6. Departures from this prompt: each one, or "none".
7. Reading and research (at most 40 lines): each skill read, each wiki article read (both wikis),
   each design source, web page or file relied on, with the fact it gave.

## Stop conditions

Stop the round and report when: script 0 fails; any step would need something outside the
authorization block; S-hash or S-ab shows any change; the pack step changes any image the tool
already wrote; or a test exposes a defect in existing `src/`: keep the test, mark FAIL, report
the line; don't fix it.
