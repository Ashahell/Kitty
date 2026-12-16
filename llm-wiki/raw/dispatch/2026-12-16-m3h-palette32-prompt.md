# M3h dispatch prompt: the 32-entry palette uniform and palettes as data (art bible E1)

> Source: Docs/Development/dispatch/m3h_palette32_opencode_prompt.md (gitignored; this is the committed copy), dispatched in the Claude Code session
> Collected: 2026-12-16
> Published: 2026-12-16

On 2026-12-16 the owner asked to "dispatch the next most logical task to Opencode, same rules".
After M3g the palette was still 16 colours hard-coded in `rv_palette`, the uniform held 16
entries and `VS_iso.vert` masked the index with `& 15u`, while the L3 profile asks for
`COLOUR PALETTE 24`. M3h was chosen as art bible E1: widen the uniform and index to 32 entries,
load palettes as compiled data (`.kpal` -> `.palbin`, `kitty --palette FILE`), and prove the upper
entries with a debug-only index shift, every default frame unchanged.

Launch: tools/h2/h2_dispatch_launch.sh with --out build/m3h-run, model
nvidia/stepfun-ai/step-5-preview, ref 8f49cb21343549aa13b5cfad3f35bd192d663c6c, harvest
build/m3h. Baselines measured before the dispatch at `8f49cb2` (code identical to `ff474e6`):
make test rc 0, `t-look checks=777 fails=0`; headless lavapipe
(`VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.json`, 300 frames) with both `build/linux/kitty`
and `build/linux-debug/kitty` gave `validation_messages=0` and the sha256 prefixes
`878c26097f01fc0c`, `43998564db836431`, `1934b465645ac710`; the Vulkan4AROS audit at `80611327`:
`Audit complete: 0 error(s), 0 warning(s)`.

The prompt as dispatched:

# opencode prompt — Kitty: Core Awakening, **M3h** (host only: the 32-entry palette uniform and palettes as data, art bible E1) (2026-12-16)

## Owner authorization (read first — opencode never edits this block)

    PHASE: M3h (host only). The owner asked on 2026-12-16 for "the next most logical task". M3g
           (ff474e6) made the renderer draw at a look profile's internal size. The palette is still
           16 colours hard-coded in render_util.cpp (rv_palette), the uniform holds 16 entries, and
           the vertex shader masks the index to 4 bits (VS_iso.vert:34 `aCol.x & 15u`). Art bible
           E1 asks for "a 32-entry palette uniform, for L1–L3 only. M0 uses 16." M3h widens the
           uniform and the index to 32 entries and lets the engine load a palette as compiled data.
           The M0 scene, its 16 colours and every default frame stay exactly as they are.
    BOOTS GRANTED: 0
    LANE: none. Nothing in this round starts an AROS guest, writes to ~/Work/lanes/, or talks to a
           spike server.
    GPU: host lavapipe only, always selected with
           VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.json on every command that creates a
           Vulkan instance. Never run anything on the NVIDIA or the AMD (RADV) driver; never
           unset or widen VK_DRIVER_FILES. If lavapipe can't run in the sandbox, the render gates
           are BLOCKED (never PASS) and the rest of the round goes on.
    WRITE: ~/Work/Kitty/ — the repo at HEAD 8f49cb2 (tree hash pinned in script 0), only:
           shaders/VS_iso.vert, shaders/FS_flat.frag, shaders/FS_dither.frag, shaders/FS_tex.frag,
           shaders/FS_ui.frag (the D155 changes only: `vec4 pal[16]` -> `vec4 pal[32]`, the mask
           `& 15u` -> `& 31u`, nothing else); src/render/render_internal.h,
           src/render/render_util.h, src/render/render_util.cpp, src/render/render_frame.cpp,
           src/render/render_init.cpp, src/app/main.cpp (the D155/D157/D158 changes only);
           src/include/look.h and src/look/look.cpp (additive: the D156 functions);
           tests/t-look.cpp (additive: new checks after the existing ones, no existing check or
           HASH line changed); new files tools/pal_parse.h, tools/pal_parse.cpp, tools/kitty-pal.cpp,
           data/pal/m0.kpal, everything under tests/pal/; and the Makefile (additive only: kitty-pal
           in TOOLS, pal_parse.o in the t-look link and its object rule, the build/pal/*.palbin rule,
           no existing rule changed except appending to a list or a prerequisite).
           Every other file this round writes goes under build/m3h/ (reports, logs, scratch,
           frames, plants).
    DO NOT EDIT: everything else, in particular src/app/m0_scene.cpp (the scene and its palette
           indices), src/render/selftest.*, src/render/tier.*, src/render/vk_ctx.*, src/sim/,
           src/include/ (except look.h), src/platform/, tools/look_parse.*, tools/kitty-look.cpp,
           data/look/*.klook, every existing test and fixture directory (tests/rooms/,
           tests/replays/, tests/look/, tests/golden/, tests/aros/, tests/m2/, …), every other
           existing file in tools/, ~/Work/Kitty/Docs/, ~/Work/Kitty/llm-wiki/, README.md, LICENSE,
           every existing build/<round>/ directory.
    BUILDS: host g++ through the repo Makefile. The AROS cross-build only through the Makefile, with
           the toolchain from the environment (`. Docs/Development/aros-env.sh`); compile and link
           only, never run on a guest.
    RUN: the repo's binaries and tests; build/linux/kitty and build/linux-debug/kitty only with
           --headless and the lavapipe VK_DRIVER_FILES above; the gates below exactly as specified;
           read-only shell commands; the Vulkan4AROS audit script (S-v4a) exactly as specified.
    VULKAN4AROS REPO, ~/Work/aros-up/, ~/Work/Opencode/, ~/.claude/: READ-ONLY.
    GIT: read-only (status, log, show, diff, rev-parse, ls-files, archive into build/m3h/). No
           commit, reset, checkout, restore, switch, branch, stash, tag, merge, rebase, push, or
           anything that moves HEAD, the index or a ref, for any reason. The owner commits after
           review.
    PACKAGES: install nothing. WEB: read-only research allowed; post nothing, download no binaries.

Don't ask for, infer, widen or grant any authorization yourself. If the work seems to need
something outside this block, stop that item, mark it FAIL or BLOCKED, and list it in the report.

## Time budget (read this)

Harness2 stops the run at 3 hours. M3g ran out of time just after its report was written: budget
for it. In W0 write `build/m3h/report.md` as a skeleton with all seven section headings, and fill
each section the moment its material exists. Write each gate's census line into
`build/m3h/census.txt` as soon as the gate finishes. Don't re-run a passing gate without a reason.
A lavapipe run of 300 frames takes seconds; don't loop renders needlessly.

## Required reading and tools (before any edit; list each in report section 7)

1. **Skills.** Read and follow every relevant skill in `~/.claude/skills/`, at least:
   `karpathy-guidelines/SKILL.md` (small, surgical changes, verifiable criteria),
   `karpathy-llm-wiki/SKILL.md` (how to query the wikis), `aros-development/SKILL.md` (the AROS
   cross-build gates, "verify before you claim") and `aros-audit/SKILL.md` (S-v4a). If your client
   loads skills itself, use it; otherwise read the files.
2. **The Kitty llm-wiki** (`llm-wiki/` in the repo, read-only): start at `wiki/index.md`; read at
   least `wiki/engine/renderer.md` (the uniform, the pipelines, golden images and why the stored
   goldens are BLOCKED), `wiki/game-design/art-bible.md` (look levels, E1 and E3),
   `wiki/process/m3-implementation.md` (M3f, M3g) and `wiki/process/opencode-dispatch-lessons.md`.
   Read the raw art bible `raw/game-design/2026-10-31-art-bible-v2a.md` §2.1 (the colour row per
   level), §3 (palette rules) and §11 E1, and `tests/golden/README.md`. Full-text search `wiki/`
   and `raw/` for `palette`, `32-entry`, `E1`, `indexed`, `colour`.
3. **The Vulkan4AROS llm-wiki** (`~/Work/projects/Vulkan4Aros/llm-wiki/`, read-only): start at
   `index.md`; consult it for the AROS build facts the S-aros gate relies on (r12, ET_REL, und=0,
   `-ffixed-r12`) and for anything it records about uniform-buffer layout (std140 arrays of
   `vec4`) or SPIR-V uniform arrays in the AROS ICD's SPIR-V VM. Where it and this prompt
   disagree, stop and report.
4. **The code you build on**: `shaders/*.vert`, `shaders/*.frag` (the `Ubo` block, `vPal`);
   `tools/kitty-shaders.cpp` (glslangValidator, `--target-env vulkan1.3`);
   `src/render/render_internal.h` (`UboData`, `RendCtx::pal`), `src/render/render_util.cpp`
   (`rv_palette`), `src/render/render_frame.cpp` (`update_ubo`, the vertex copy at about line 116,
   36-byte vertices with the palette index in byte 24), `src/render/render_init.cpp` (line 116
   `rv_palette(r->pal)`, the probe's UBO at about line 1150, the vertex attribute
   `VK_FORMAT_R8G8B8A8_UINT` at offset 24); `src/app/main.cpp` (`parse_args`, the debug-only
   option pattern under `KITTY_DEBUG`, `--look`); `src/include/look.h`, `src/look/look.cpp`,
   `tools/look_parse.cpp`, `tools/kitty-look.cpp`, `tests/t-look.cpp` (M3f/M3g: copy their house
   style for the parser, the compiled record and the tool).
5. **Internet research only where the wikis and sources fall short** (for example, std140 array
   stride, or GLSL `uint` array indexing rules). Cite each fact you rely on (file:line or URL).
6. **The Vulkan4AROS audit script** (gate S-v4a below).

## What this task is

Today every fragment shader reads `ubo.pal[vPal]` from a 16-entry `vec4` array, the vertex shader
masks the vertex's palette byte to 4 bits, and the 16 colours come from a table in
`rv_palette`. Art bible E1 asks for 32 entries on the indexed levels (L1–L3). M3h:

- widens the uniform and the index to 32 entries (shaders, `UboData`, `RendCtx::pal`,
  `rv_palette`, the probe's UBO), with entries 16–31 zero by default, so every default frame is
  unchanged byte for byte;
- adds a palette file (`.kpal`, text, host-parsed) compiled to a small checked binary
  (`.palbin`), the way M3g compiled look profiles, and a `kitty --palette FILE` option;
- proves the upper 16 entries reach the shaders with a debug-only index shift.

The M0 scene and its colours don't change. Which palette a chapter uses, palette cycling and the
true-colour path are later rounds.

## Verified facts (measured 2026-12-16 — don't re-derive, don't contradict)

| Fact | Measured |
|---|---|
| Repo | `~/Work/Kitty`, `main` at `8f49cb2` (tree `83416507`), clean. Code identical to `ff474e6` (M3g); only `llm-wiki/` changed since. |
| Host gates at HEAD | `make test` rc 0 (18 suites, `t-look checks=777 fails=0`); `make test-ubsan` rc 0; `build/tools/kitty-lint src` rc 0; `tests/rooms/check.sh`: `CENSUS rooms pass=45 fails=0 blocked=0`; `make linux` and `make linux-debug` rc 0; 72 HASH lines in t-sim … t-look. |
| Headless lavapipe | `VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.json build/linux/kitty --headless --frames 300 --dump 0,150,299 --out DIR` → rc 0, `shaders=5 pipelines=5`, `validation_messages=0`; three 327680-byte frames. sha256 prefixes `frame_000` `878c26097f01fc0c`, `frame_150` `43998564db836431`, `frame_299` `1934b465645ac710`. `build/linux-debug/kitty` with the same arguments gives the same three prefixes. System Mesa 26.3.1 lavapipe: frames are compared on this machine only, never stored as goldens. |
| Uniform | `struct UboData { float vp[16]; float pal[16][4]; float params[4]; }` (`render_internal.h:28`); the GLSL block `mat4 vp; vec4 pal[16]; vec4 params;` in all five shaders; `RendCtx::pal` is `float pal[16][4]` (`render_internal.h:110`); `rv_palette(float pal[16][4])` (`render_util.cpp:184`) writes 16 RGBA8 colours / 255; `update_ubo` (`render_frame.cpp:6`) copies 16 entries and zeroes `params`; the probe fills its own UBO with `rv_palette(u->pal)` (`render_init.cpp:1152`). |
| Index | `VS_iso.vert:34` `vPal = aCol.x & 15u;` from `layout(location = 2) in uvec4 aCol` (`R8G8B8A8_UINT`, offset 24). The M0 scene's indices are all in 0..9 (`m0_scene.cpp`: walls 1–3, blocks 3/6/9, cats 4/5 and +1, tex quad 6, prop 9, UI bar 7). Vertices are 36 bytes, copied with `memcpy(r.vmap, s->verts, nv * 36)` at `render_frame.cpp:116`. |
| Shaders | `make shaders` runs `build/tools/kitty-shaders shaders build/spv` (glslangValidator `-V --target-env vulkan1.3`); `aros-pkg` copies `build/spv/*.spv`. |
| Profiles | `data/look/l1.klook` `COLOUR PALETTE 4`, `l2` `PALETTE 16`, `l3` `PALETTE 24`, `l4` `COLOUR TRUE`. |
| AROS build | `. Docs/Development/aros-env.sh`; `make aros` rc 0 at `und=0 r12=0`; `make aros-m2 aros-m3a aros-m4a aros-m3d aros-m3e aros-m3f` → six `PASS` lines. |
| Vulkan4AROS audit baseline | `bash ~/Work/projects/Vulkan4Aros/scripts/aros_audit.sh` at `80611327`: rc 0, `Audit complete: 0 error(s), 0 warning(s)`. The sandbox denies `cd` into that directory; M3e–M3g ran it by full path. If it can't run, the gate is BLOCKED. |

## Design deltas (D155–D159 are new — implement exactly; list them in the report)

**D155 — 32 entries.** All five shaders: `vec4 pal[32]` in the `Ubo` block, nothing else in the
block changes order. `VS_iso.vert`: `vPal = aCol.x & 31u;`. `UboData::pal` and `RendCtx::pal`
become `float pal[32][4]`; `rv_palette` takes `float pal[32][4]`, writes the same 16 colours to
entries 0–15 exactly as today and zeroes 16–31; `update_ubo` copies 32 entries; the probe's UBO
gets the same 32 entries. Check (a static assert or a t-look-free compile check is fine) that
`sizeof(UboData)` equals the std140 size of the GLSL block (64 + 32*16 + 16 = 592 bytes) and that
`params` sits at offset 576.

**D156 — the compiled palette.** In `src/look/look.cpp` (declared in `look.h`), no stdio, no
allocation:

- `struct LookPalette { char name[16]; u32 n; u8 rgb[32][3]; }` (`n` 1..32; entries past `n`
  zero).
- `bool pal_check(const LookPalette&)`: name 1..15 of `[A-Za-z0-9_]` NUL-padded, `n` 1..32,
  every entry at index ≥ `n` all zero.
- `u32 pal_encode(const LookPalette&, u8* out, u32 cap)` and
  `bool pal_decode(const u8* in, u32 n, LookPalette* out)`: a fixed little-endian record — magic
  `KPAL`, `u32` version 1, `u32` count, the 16 name bytes, 32×3 colour bytes, then the FNV-1a 64
  of all preceding bytes as a little-endian `u64`. Encode returns the byte count (0 if `cap` is
  too small or `pal_check` fails). Decode refuses (false, `*out` zeroed): a wrong size, magic or
  version, a checksum mismatch, and anything failing `pal_check`. Bytes one at a time with shifts;
  never `memcpy` a struct.

`tools/pal_parse.{h,cpp}`: the `.kpal` grammar in look_parse's house style (one Guru line naming
the file, the line number and the reason on any refusal; at most 8 fields on a line; `;` comments,
blank lines, tabs):

    PAL <name>              first non-comment line
    N <count>               1..32, exactly once
    C <index> <r> <g> <b>   index 0..count-1, each exactly once; r g b 0..255 decimal

Every index 0..count-1 must appear exactly once. `tools/kitty-pal.cpp`: `kitty-pal IN.kpal
OUT.palbin` parses, encodes, writes with `pl_write_file`; rc 0 on success, rc 1 with the Guru line
otherwise. `data/pal/m0.kpal` holds the 16 colours of `rv_palette` exactly (`PAL m0`, `N 16`).
The Makefile builds `build/pal/m0.palbin` from `data/pal/*.kpal` and `make linux` depends on it.

**D157 — the engine option.** `kitty --palette FILE` (any mode that renders): read with
`pl_read_file`, `pal_decode`, and write the decoded colours to `RendCtx::pal` as `c / 255.0f`
(RGB) with alpha `1.0f` for entries 0..n-1, and zero for n..31, before the first frame. A file that
can't be read or decoded logs one line and exits rc 2 before Vulkan starts. With `--look` whose
profile has `COLOUR TRUE`, `--palette` is refused (one log line, rc 2): E1 is for the indexed
levels only. The profile's palette count is the art budget of a chapter's rooms, not enforced on
the M0 scene this round; say so in a comment. At startup log one line
`palette=<name|builtin> n=<count>` (`builtin n=16` without `--palette`). Add `--palette FILE` to
`usage()`. `--palette` is refused with `--tier-probe`, as `--look` is.

**D158 — the debug index shift.** A debug-only option `--plant-pal-shift N` (accepted only in
`KITTY_DEBUG` builds, refused in release with the existing "plant options are debug-only" pattern;
N in 0..22, so the M0 scene's indices 0..9 stay below 32): when the vertices are copied to the
vertex buffer, add N to each vertex's palette byte (byte 24 of each 36-byte vertex) in the copy,
never in the scene. Without the option the copy is byte-identical to today's `memcpy`.

**D159 — tests and render gates.**

- Append to `tests/t-look.cpp`, after every existing check (no existing check or HASH line
  changes): `data/pal/m0.kpal` parses to `n=16` with the exact 16 colours of `rv_palette`
  (constants in the test, worked out from `render_util.cpp`), survives encode → decode field for
  field; one refusal per grammar rule from fixtures under `tests/pal/bad/` (missing `PAL`, missing
  `N`, `N 0`, `N 33`, a duplicate `N`, an index ≥ count, a duplicate index, a missing index, a
  component of 256, a negative or non-decimal number, a 9th field, a bad name), each with its Guru
  line number and reason; `pal_decode` refuses truncated by one byte, one extra byte, bad magic,
  version 2, a flipped checksum bit, an entry past `n` that is non-zero (checksum recomputed);
  encode refuses a `cap` one byte short. `tests/pal/good/m0_hi.kpal`: `PAL m0_hi`, `N 32`,
  entries 0–15 all `255 0 255`, entries 16–31 the 16 M0 colours in order. No new HASH line.
- Render gates (scripts under `build/m3h/`; every run with the lavapipe `VK_DRIVER_FILES`,
  `--headless --frames 300 --dump 0,150,299`):
  - **A/B default:** build `build/m3h/base/` from `git archive 8f49cb2`; its frames and the new
    build's frames with no option are byte-identical (all three), and match the facts' sha256
    prefixes.
  - **m0 palette:** `--palette build/pal/m0.palbin` frames, and `--look build/look/l1.lookbin
    --palette build/pal/m0.palbin` frames, are byte-identical to the default's.
  - **Upper entries:** with `build/linux-debug/kitty`, `--palette m0_hi.palbin
    --plant-pal-shift 16` frames are byte-identical to `build/linux-debug/kitty` default frames.
    And `--palette m0_hi.palbin` without the shift differs from the default in every dumped frame
    (the scene then reads magenta), with `validation_messages=0`.
  - **Refusals:** `--look build/look/l4.lookbin --palette build/pal/m0.palbin` → rc 2 with its log
    line; a junk `.palbin` → rc 2; release `--plant-pal-shift 16` → refused; `--plant-pal-shift 23`
    in debug → refused.

## Work items

1. **W0** — script 0 (`build/m3h/s0.sh`): record HEAD and tree, check both equal the pins and that
   `git status --porcelain` is empty; build `build/m3h/base/` from `git archive 8f49cb2` (suites,
   tools, shaders, `make linux` and `make linux-debug`) for the S-hash and A/B baselines; render
   the base frames. Write the report skeleton.
2. **W1** — the reading, with notes for report section 7.
3. **W2** — D155 (shaders and uniform), then the A/B default gate at once: it must stay
   byte-identical before anything else is built on it.
4. **W3** — D156 and `kitty-pal`, with the D159 tests.
5. **W4** — D157 and D158.
6. **W5** — the render gates, the plants, the gates, the census, the report.

## Known-bad plants (under `build/m3h/plant/`, applied to a copy, never left in the tree)

(a) `pal_decode` skips the checksum → `t-look` FAILs; (b) the parser accepts a duplicate index →
`t-look` FAILs; (c) `VS_iso.vert` keeps `& 15u` → the upper-entries gate FAILs (the shifted frames
read entries 0–15, magenta); (d) `rv_palette` fills entries 16–31 with a non-zero colour while the
shader still reads only 0–15 → name the gate that catches it, or report it as uncaught and why
(that is an acceptable answer); (e) `--palette` writes the colours with alpha 0 → name the gate
that catches it or report it as uncaught and why. S-canfail counts (a)–(c) as required; report
(d) and (e) as found.

## Acceptance gates (each output in `build/m3h/logs/<name>.out`)

| Gate | Command | PASS when |
|---|---|---|
| S0.pin | script 0 | HEAD `8f49cb2`, tree `83416507…` recorded; tree clean at start (stops the round on FAIL) |
| S-host | `make test` | rc 0, every suite rc 0 |
| S-ubsan | `make test-ubsan` | rc 0 |
| S-lint | `build/tools/kitty-lint src` (after `make tools`) | rc 0 |
| S-engine | `make shaders linux linux-debug` | rc 0; `build/pal/m0.palbin` exists; five `.spv` rebuilt |
| S-layout | the D155 size/offset check | `sizeof(UboData)` 592, `params` at 576 |
| S-hash | HASH lines of `t-sim`, `t-snapshot`, `t-input`, `t-level`, `t-flowfield`, `t-session`, `t-hub`, `t-seq`, `t-look`, and `make replays` output | byte-identical to `build/m3h/base/`; any change is a FAIL |
| S-rooms | `tests/rooms/check.sh` | `CENSUS rooms pass=45 fails=0 blocked=0`, `ROOMS PASS` |
| S-look | `build/tests/t-look`, run twice | rc 0, `fails=0`, more checks than 777, the four `HASH look.*` lines unchanged, both runs byte-identical |
| S-ab | D159 A/B default and m0 palette | every comparison byte-identical; the default frames match the facts' prefixes |
| S-upper | D159 upper entries | shifted m0_hi equals debug default in all three frames; unshifted m0_hi differs in all three; `validation_messages=0` |
| S-refuse | D159 refusals | each refusal rc 2 (or the existing debug-only refusal) with its log line |
| S-canfail | plants (a)–(c) | each FAILs its gate; (d) and (e) reported as found |
| S-aros | `. Docs/Development/aros-env.sh && make aros aros-m2 aros-m3a aros-m4a aros-m3d aros-m3e aros-m3f` | `make aros` rc 0; six `PASS` lines; every `aros-gates:` line at `und=0 r12=0` |
| S-v4a | `bash ~/Work/projects/Vulkan4Aros/scripts/aros_audit.sh` (read-only; temp files only under /tmp) | runs to its summary line and reads `0 error(s), 0 warning(s)`, or its ERROR lines are only environment errors that also appear at `80611327` on a re-run (say which); if it can't run in the sandbox: BLOCKED with the reason, never PASS |

If lavapipe can't run in the sandbox, S-ab, S-upper, the render refusals and plant (c) are
BLOCKED with the error line; everything else still runs.

`build/m3h/census.txt` lists every gate line verbatim and ends
`CENSUS chain ok gates=<n> pass=<n> fails=<n> blocked=<n>`.

## Report (`build/m3h/report.md`)

1. The census, copied from `census.txt`.
2. FAIL and BLOCKED gate lines, copied, nothing appended.
3. D155–D159 as implemented, one line each with file paths; line counts changed per file; the
   `.palbin` byte layout and size; the measured `sizeof(UboData)` and `params` offset.
4. Each plant: what it changes, the gate it breaks, the FAIL line (or, for (d) and (e), why it is
   uncaught).
5. Files changed, from `git status --porcelain`, and the full `git diff --stat`.
6. Departures from this prompt: each one, or "none".
7. Reading and research: each skill read, each wiki article read (both wikis), each design source,
   web page or file relied on, with the fact it gave.

## Stop conditions

Stop the round and report when: script 0 fails; any step would need something outside the
authorization block; S-hash or the A/B default shows any change; or a test exposes a defect in
existing `src/`: keep the test, mark FAIL, report the line; don't fix it.
