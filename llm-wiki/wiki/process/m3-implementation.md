# M3 implementation status

> Sources: M3a Harness2 run and commit, 2026-12-10; Upstream AROS Vulkan and V4A status, 2026-12-10; Dell E6320 M2 harness and t-flowfield, 2026-12-10; M3b host prompt, 2026-12-10; M3c port and the Dell run, 2026-12-13; Engine design rev 5, 2026-10-30; M3b first run lost and re-dispatch, 2026-12-14; M3b second run and M4b review, 2026-12-14; M4b Dell run, 2026-12-14; M3b t-save on the Dell, 2026-12-14; main pushed at 37c3532, 2026-12-15; M3d Hub v0 run, review and commit, 2026-12-15; Engine build fix merged, 2026-12-15; M3e dispatch prompt, 2026-12-15; M3e run review, 2026-12-15; M3e gates on the Dell, 2026-12-15; M3f dispatch prompt, 2026-12-16; M3f run, review and commit, 2026-12-16; M3f gates on the Dell, 2026-12-16; M3g dispatch prompt, 2026-12-16; M3g run review and commit, 2026-12-16; M3g gates on the Dell, 2026-12-16; M3h dispatch prompt, 2026-12-16; M3h run, review and commit, 2026-12-16; M3h gates on the Dell, 2026-12-16; M3i dispatch prompt, 2026-12-16; M3k run, review and commit, 2026-12-17; M3k gates on the Dell, 2026-12-17; M3l dispatch prompt, 2026-12-17; M3l run, review and commit, 2026-12-18; M3l gates on the Dell, 2026-12-18; the engine on the Dell at M3l, 2026-12-18; the engine windowed on the Dell, 2026-12-18; M3m dispatch prompt, 2026-12-18; M3s run, review and commit, 2026-12-22; M3t dispatch prompt, 2026-12-22; M3t run, review and commit, 2026-12-22; M3u dispatch prompt, 2026-12-22; M3u run, review and commit, 2026-12-22; M3v dispatch prompt, 2026-12-22; M3w dispatch prompt, 2026-12-22; M3v run, review and commit, 2026-12-23; M3w run, review and commit, 2026-12-23; M3x dispatch prompt, 2026-12-23; M3y dispatch prompt, 2026-12-23; M3x run, review and commit, 2026-12-23; M3y run, review and commit, 2026-12-23; gcc 16 build and rooms on the Dell, 2026-12-23; M3z dispatch prompt, 2026-12-23; M3z review, 2026-12-23
> Raw: [M3a run, committed 4e75ff2](../../raw/reviews/2026-12-10-m3a-harness2-run-committed.md); [Upstream AROS Vulkan and V4A status](../../raw/platform/2026-12-10-upstream-aros-vulkan-and-v4a-status.md); [Dell E6320 run](../../raw/reviews/2026-12-10-dell-e6320-m2-h7-and-flowfield.md); [M3b host prompt](../../raw/dispatch/2026-12-10-m3b-host-prompt.md); [Engine design rev 5](../../raw/engine-design/2026-10-30-engine-design-rev5.md); [M3c port and the Dell run](../../raw/platform/2026-12-13-m3c-port-and-dell-run.md); [the Dell's guest logs](../../raw/platform/2026-12-13-dell-windowed-runs.md); [AGENTS.md record](../../raw/project/2026-10-30-agents-md.md); [M3b first run lost, re-dispatched](../../raw/reviews/2026-12-14-m3b-first-run-lost-and-redispatch.md); [M3b second run, M4b review](../../raw/reviews/2026-12-14-m3b-second-run-and-m4b-review.md); [M4b Dell run](../../raw/process/2026-12-14-m4b-dell-run.md); [M3b t-save on the Dell](../../raw/reviews/2026-12-14-m3b-t-save-on-the-dell.md); [M3b applied, pushed at 37c3532](../../raw/process/2026-12-15-main-push-37c3532.md); [M3d Hub v0](../../raw/reviews/2026-12-15-m3d-hub-v0-run-review-and-commit.md); [Engine build fix](../../raw/reviews/2026-12-15-engine-build-fix-merged.md); [M3e dispatch](../../raw/dispatch/2026-12-15-m3e-seq-player-prompt.md); [M3e review](../../raw/reviews/2026-12-15-m3e-seq-player-run-review-and-commit.md); [M3e on the Dell](../../raw/reviews/2026-12-15-m3e-gates-on-the-dell.md); [M3f dispatch prompt](../../raw/dispatch/2026-12-16-m3f-look-profiles-prompt.md); [M3f run, committed 2d408ca](../../raw/reviews/2026-12-16-m3f-look-profiles-run-review-and-commit.md); [M3f gates on the Dell](../../raw/reviews/2026-12-16-m3f-gates-on-the-dell.md); [M3g dispatch prompt](../../raw/dispatch/2026-12-16-m3g-look-render-size-prompt.md); [M3g run review and commit](../../raw/reviews/2026-12-16-m3g-look-render-size-run-review-and-commit.md); [M3g gates on the Dell](../../raw/reviews/2026-12-16-m3g-gates-on-the-dell.md); [M3h dispatch prompt](../../raw/dispatch/2026-12-16-m3h-palette32-prompt.md); [M3h run, committed f104a13](../../raw/reviews/2026-12-16-m3h-palette32-run-review-and-commit.md); [M3h gates on the Dell](../../raw/reviews/2026-12-16-m3h-gates-on-the-dell.md); [M3i dispatch prompt](../../raw/dispatch/2026-12-16-m3i-l4-key-light-prompt.md); [M3i review](../../raw/reviews/2026-12-17-m3i-l4-key-light-run-review-and-commit.md); [M3i on the Dell](../../raw/reviews/2026-12-17-m3i-gates-on-the-dell.md); [M3j dispatch prompt](../../raw/dispatch/2026-12-17-m3j-l4-point-lights-prompt.md); [M3j review, committed 8305535](../../raw/reviews/2026-12-17-m3j-l4-point-lights-run-review-and-commit.md); [M3j gates on the Dell](../../raw/reviews/2026-12-17-m3j-gates-on-the-dell.md); [M3k dispatch prompt](../../raw/dispatch/2026-12-17-m3k-l4-alpha-blend-prompt.md); [M3k review](../../raw/reviews/2026-12-17-m3k-l4-alpha-blend-run-review-and-commit.md); [M3k on the Dell](../../raw/reviews/2026-12-17-m3k-gates-on-the-dell.md); [M3l prompt](../../raw/dispatch/2026-12-17-m3l-l4-soft-fog-prompt.md); [M3l run, committed 256257a](../../raw/reviews/2026-12-18-m3l-l4-soft-fog-run-review-and-commit.md); [M3l on the Dell](../../raw/reviews/2026-12-18-m3l-gates-on-the-dell.md); [The engine on the Dell at M3l](../../raw/reviews/2026-12-18-engine-on-the-dell-at-m3l.md); [The engine windowed on the Dell](../../raw/reviews/2026-12-18-engine-windowed-on-the-dell-at-m3l.md); [M3m prompt](../../raw/dispatch/2026-12-18-m3m-l4-cut-ladder-prompt.md); [M3m run, review and commit](../../raw/reviews/2026-12-18-m3m-l4-cut-ladder-run-review-and-commit.md); [L4 cut ladder on the Dell](../../raw/reviews/2026-12-18-l4-cut-ladder-on-the-dell.md); [Settings menu decision](../../raw/project/2026-12-18-settings-menu-decision.md); [M3n prompt](../../raw/dispatch/2026-12-18-m3n-graphics-settings-prompt.md); [M3n runs, review and commit](../../raw/reviews/2026-12-18-m3n-graphics-settings-run-review-and-commit.md); [M3r dispatch](../../raw/dispatch/2026-12-21-m3r-boot-splash-prompt.md); [M3r runs, review and commit](../../raw/reviews/2026-12-21-m3r-boot-splash-runs-review-and-commit.md); [M3s run, review and commit](../../raw/reviews/2026-12-22-m3s-assets-skin-v0-run-review-and-commit.md); [M3t dispatch](../../raw/dispatch/2026-12-22-m3t-palette-pass-prompt.md); [M3t run, review and commit](../../raw/reviews/2026-12-22-m3t-palette-pass-run-review-and-commit.md); [M3u dispatch](../../raw/dispatch/2026-12-22-m3u-lock-pedestals-prompt.md); [M3u run, review and commit](../../raw/reviews/2026-12-22-m3u-lock-pedestals-run-review-and-commit.md); [M3v dispatch prompt](../../raw/dispatch/2026-12-22-m3v-clone-locks-prompt.md); [M3w dispatch prompt](../../raw/dispatch/2026-12-22-m3w-engine-room-prompt.md); [M3v run, review and commit](../../raw/reviews/2026-12-23-m3v-clone-locks-run-review-and-commit.md); [M3w run, review and commit](../../raw/reviews/2026-12-23-m3w-engine-room-run-review-and-commit.md); [M3x dispatch prompt](../../raw/dispatch/2026-12-23-m3x-playable-rooms-prompt.md); [M3y dispatch prompt](../../raw/dispatch/2026-12-23-m3y-random-play-prompt.md); [M3x run, review and commit](../../raw/reviews/2026-12-23-m3x-playable-rooms-run-review-and-commit.md); [M3y run, review and commit](../../raw/reviews/2026-12-23-m3y-random-play-run-review-and-commit.md); [gcc 16 build and rooms on the Dell](../../raw/reviews/2026-12-23-gcc16-build-and-rooms-on-the-dell.md); [M3z dispatch prompt](../../raw/dispatch/2026-12-23-m3z-room-controls-prompt.md); [M3z review](../../raw/reviews/2026-12-23-m3z-room-controls-run-review-and-commit.md)
> Updated: 2026-12-23

## Overview

M3 is the Chapter 1 vertical slice (engine design rev 5 §12: `assets/` skin v0, `ui/`, palette
pass, save tree, disk `Boing!`). Its art-dependent parts wait for an owner decision, so it is
built in host-only rounds first, each dispatched to OpenCode through Harness2 with
`BOOTS GRANTED: 0`.

## M3a — flowfield core and two-slot save (committed `4e75ff2`)

- Deltas D105–D110: the integer flowfield module (multi-source BFS, N, E, S, W ties), the D106
  export of `gate_at`/`gate_open`, the `FfCache` outside `World`, the `KSAVE 1` two-slot save
  (`sv_encode`/`sv_decode`/`sv_pick`/`sv_save`/`sv_load`), and the `aros-m3a` cross-build.
- Harness2 run (`opencode/big-pickle`): 11/11 PASS, reproduced independently (46 HASH lines
  identical, all 14 corpus replays `MATCH`, `AROS-M3A PASS` at `und=0 r12=0`).
- Review fixes before the commit: the cache builds straight into its slot (no ~48 KiB
  `FlowField` on the stack) and a refused rebuild empties the field; `t-flowfield checks=93
  fails=0`.
- A second, uncommitted M3a written by the OpenCode desktop app outside the sandbox was found in
  `main`'s tree; the owner chose the Harness2 patch, and the other copy sits on the local branch
  `m3a-desktop-backup` (`3ce7cf6`, not pushed).

## M3b — the save tree on disk (committed `37c3532`, 2026-12-15)

Fixes what the M3a review left open: no code creates `Saves/Kitty/v1/`; the path join gives
`PROGDIR:/Saves` on AROS (the parent of the program's directory); t-save needs a shell.

- D111 `pl_make_dir`/`pl_delete_file` in new `src/platform/{linux,aros}/fs.cpp`; D112 `sv_path`
  (no `/` after a root ending in `:` or `/`); D113 `sv_save` creates the three levels, never the
  root; D114 t-save without `std::system`, with fresh-install and refusal cases; D115 the links.
- The prompt requires the relevant skills, both llm-wikis (Kitty and Vulkan4AROS), source or web
  research with citations, and the Vulkan4AROS audit as gate S-v4a (baseline `4 error(s), 0
  warning(s)`, all outside Kitty). 12 gates; HEAD pinned at `1765eb5`.
- First run (2026-12-10): 12/12, reproduced independently (`t-save checks=187 fails=0`, hashes and
  the 14 replays unchanged, both AROS targets pass); no defect in review. Its one departure: the
  test-ubsan t-save also needs `fs.o`.
- The verified patch was lost before it was applied (its only copy sat in a session scratch folder
  that was wiped). Lesson: a run's output goes under the repo's ignored `build/`, not a scratch
  folder.
- Re-dispatched 2026-12-14 on `e6fc797` (after M3c and M4a), facts re-measured, the test-ubsan link
  written into D115, `t-session` added to S-hash, and S-v4a expecting the now-clean audit (`0
  error(s), 0 warning(s)` at Vulkan4AROS `5089788d`).
- Second run (2026-12-14): `CENSUS chain ok gates=12 pass=12 fails=0 blocked=0`, 13 plants all
  caught, reaching Harness2's 3-hour limit only after its report. Reproduced on a fresh worktree:
  `t-save checks=182 fails=0`, no `system(` in t-save, hashes and replays unchanged, `AROS-M3A
  PASS`, `AROS-M2 PASS`; no defect in review; on the Dell `t-save checks=182 fails=0`. Not applied to
  `main` at the time of writing.
- Both the run and the re-run hit a defect already on `main`: `tests/t-session.cpp` reads
  `build/m4a/rooms/r43_forkjoin.room`, an untracked M4a output, so a fresh checkout fails
  t-session (`FAIL r43 parses`). See [M4 implementation status](m4-implementation.md).

## M3d — Hub v0 (committed `978ebd7`, 2026-12-15)

The flowfield's first reader (delta F1). Host-only simulation: a `.hub` file (1..4 places,
1..16 Nybbles with routes of 1..8 `place:dwell` stops) parsed by `tools/hub_parse` with
line-numbered Guru refusals; `src/hub/hub.cpp` steps each Nybble WALK → DWELL → next stop,
one cell per `TICKS_PER_CELL` along its place's field, STUCK when the place is unreachable
until `hub_rebuild`. A Nybble d cells away arrives on tick d * 8 + 1; Nybbles don't block each
other in v0. `hub_hash` is separate from `hash_state`, so `World` and every existing hash are
unchanged. No rendering, no save of hub state, no Shell kiosk or Prefs drawer yet.

Opencode's Harness2 run passed 10 of 11 gates; the Vulkan4AROS audit was blocked in the sandbox
and run here instead (0 errors, 0 warnings). Review changes: the derived fields (about 230 KB)
were split out of `HubState` into `HubFields`, and `hub_init` validates its definition. On
`main`: `t-hub checks=119 fails=0`, 4 `HASH hub.*` lines, `CENSUS rooms pass=45`,
`AROS-M3D PASS`. The run also found that `make linux` / `make aros` fail on `main` (no object
rule for `src/session/`); that fix is a separate task.

> **Status: Outdated** (2026-12-15)
> The build fix is merged as `d0fc4a4`. There were two breaks: no `src/session/` object rule
> since M4a (`18d6904`), and the AROS engine link missing M3b's `platform/aros/fs.cpp` since
> `37c3532`. All four engine variants build again.

## M3e — the in-engine cutscene player v0 (dispatched 2026-12-15)

GDD v3 §4.2: in-engine cutscenes are "scripted sequences on the replay/input-log path",
deterministic and skippable. M3e builds the player's simulation side, host only, pinned at
`5402a91`, Harness2 on Step 5 preview, output `build/m3e-run/`:

- D140: a `.kseq` file (`SEQ`, `ROOM`, `LOG` of 2 B/tick pairs, `LEN` 1..3000, and `CUE <tick>`
  lines of kind `SUB`, `CLEAR`, `CAM`, `LOOK`), parsed by `tools/seq_parse` with Guru refusals.
- D141: `SeqState` outside `World`; each `seq_tick` ticks the World with the log line (idle past
  its end) through `tick`, then fires that tick's cues in file order; `seq_skip` is the same loop
  run to the end, never a shortcut.
- D142: `seq_hash`, separate from `hash_state`.
- D143: fixtures and `t-seq` (a hand-worked cue table, the replay-path equality with
  `lv_replay`, skip from tick 0 and from tick 137, hash sensitivity).
- D144: `t-seq` in the test targets, engine object rules for `src/seq/` in all four variants
  (with a new gate that `make linux` keeps building), and `aros-m3e`.

12 gates; no rendering, audio, locale loading or movie clips. Baselines: `CENSUS rooms pass=45`,
Vulkan4AROS audit at `4ea8b682` 0 errors and 0 warnings.

**Committed 2026-12-15 as `aaeff50`.** The run passed 12/12 (`CENSUS chain ok gates=12 pass=12`),
the audit gate included. Review fixes: a cue on tick `LEN` is allowed (the parser had refused it),
and `seq_start` now validates its definition and returns `bool` (a `len` 0 definition made
`seq_skip` loop forever). On `main`: `t-seq checks=133 fails=0`, the 64 existing HASH lines
identical to `91fd4f5`, `ROOMS PASS`, `make linux` and `make aros` building, `AROS-M3E PASS`.

## M3f — E3 look profiles as data, v0 (committed `2d408ca`, 2026-12-16)

The L4 test room needs art bible E3 first ("a look profile per chapter, loaded as data"), and no
engine code knew a look level except the seq `LOOK` cue. M3f builds E3's data side, host only,
pinned at `07a669e`, Harness2 on Step 5 preview, output `build/m3f-run/`; the renderer is not
touched:

- D145: a `.klook` profile (`LOOK`, `RES BASE`, `RES ENH` or `RES ENH WINDOW`, `PIXEL`, `UPSCALE`,
  `COLOUR`, `SHADE`, `TEX`, `TRANSP`, `SHADOW`, `AA`, `LIGHTS`, `FX`, `TRIS`), parsed by
  `tools/look_parse` with Guru refusals, including art bible §2's cross-field rules (no AA on the
  baseline, per-pixel light and alpha only with true colour).
- D146: `src/look/` with its own `LookTier` (no `render_types.h`, no sim header):
  `look_set_check`, `look_for_chapter` (Ch5 at L4), `look_for_hub` (L1 before any chapter),
  `look_resolve` (internal size, integer scale with the pixel aspect, linear, MSAA) and `look_hash`.
- D147: `data/look/l1.klook` to `l4.klook`, the art bible §2.1 proposed values (TRIS 3000, 3000,
  6280, 17000).
- D148: bad fixtures and `t-look` (the profile table, a hand-worked resolve table, hash
  sensitivity), four `HASH look.*` lines.
- D149: `t-look` in the test targets, engine object rules for `src/look/`, and `aros-m3f`.

13 gates. Baselines: 17 suites, `t-seq checks=133`, Vulkan4AROS audit at `84eee808` 0 errors and
0 warnings.

**Committed 2026-12-16 as `2d408ca`.** The run passed 13/13 (`CENSUS chain ok gates=13 pass=13`),
the audit gate included, and found no D147 cell differing from the art bible. Review fix: the
parser refuses a line with more than 8 fields instead of silently dropping the rest. On `main`:
`t-look checks=353 fails=0`, 68 HASH lines identical, `ROOMS PASS`, `make linux` and `make aros`
building, `AROS-M3F PASS`.

## M3g — the renderer takes its internal size from a look profile (committed 2026-12-16)

E3's first renderer slice, host only, pinned at `b2a1ced`, Harness2 on Step 5 preview, output
`build/m3g-run/`. The renderer drew at a hard-coded 320x256; M3g lets it render the M0 scene at a
profile's baseline size, shaders, palette and shading unchanged:

- D150: `look_check`, `look_encode`/`look_decode` (a `KLOK` little-endian record with an FNV-1a
  64 checksum) and the `kitty-look` tool; the runtime never parses text.
- D151: a `RenderLook` replaces every 320/256 literal (images, render pass, viewport, readback,
  dump); the blit keeps integer nearest scaling with the pixel aspect, or linear on L4; the NVK
  tier uses the baseline target for now.
- D152: `kitty --look FILE`; without it nothing changes.
- D153: encode/decode and `look_check` tests appended to `t-look`.
- D154: lavapipe-only render gates (`VK_DRIVER_FILES` set to lavapipe; NVIDIA and RADV
  forbidden): frames byte-identical to `b2a1ced` with no profile and with L1, exact sizes for
  L2–L4, a coverage check against L1, and a `look_blit_rect` table.

15 gates. Baseline frames: three 327680-byte frames, sha256 prefixes `878c26097f01fc0c`,
`43998564db836431`, `1934b465645ac710`.

Committed as `ff474e6` after review. The run's census read `CENSUS chain ok gates=15 pass=15
fails=0 blocked=0`; `t-look checks=777 fails=0`. Review fix: the tier probe's `RendCtx` moved off
the stack, since `RendCtx::pixels` is now 1,310,720 bytes, past the 256 KiB AROS startup-stack
floor. On `main` the default frames match the three prefixes, L2 renders at 640x256 and L3/L4 at
640x512 with `validation_messages=0`, and all six AROS targets pass.

## M3h — the 32-entry palette uniform and palettes as data (committed `f104a13`, 2026-12-16)

Art bible E1, host only, pinned at `8f49cb2`, Harness2 on Step 5 preview, output `build/m3h-run/`.
The palette was 16 colours in `rv_palette`, the uniform held 16 entries and `VS_iso.vert` masked
the index with `& 15u`; the L3 profile asks for `COLOUR PALETTE 24`.

- D155: `vec4 pal[32]` in all five shaders, the mask `& 31u`, `UboData`/`RendCtx::pal` 32 entries
  (entries 16–31 zero), the uniform checked at 592 bytes with `params` at 576.
- D156: `pal_check`, `pal_encode`/`pal_decode` (a `KPAL` record with an FNV-1a 64 checksum), the
  `.kpal` grammar in `tools/pal_parse`, the `kitty-pal` tool and `data/pal/m0.kpal`.
- D157: `kitty --palette FILE`, refused with a `COLOUR TRUE` profile and with `--tier-probe`.
- D158: a debug-only `--plant-pal-shift N` that adds N to each vertex's palette byte in the copy.
- D159: t-look checks and lavapipe-only render gates: default, `m0` and L1+`m0` frames
  byte-identical to `8f49cb2`; the shifted `m0_hi` palette equals the debug default.

Committed as `f104a13` after review. The run read `CENSUS chain ok gates=15 pass=15 fails=0
blocked=0`; plants (d), a non-zero built-in upper half, and (e), alpha 0, were UNCAUGHT. The review
added a check for (d): the built-in palette and `m0` shifted by 16 both read `8cdf93776ff905c0`;
it is not in a committed test, since t-look cannot reach `rv_palette`. Review fix: `linux-debug`
builds the compiled palette too. Default and `m0` frames still read
`878c26097f01fc0c 43998564db836431 1934b465645ac710`.

## M3i — the L4 key light, the first true-colour pipeline set (committed `50a522b`, 2026-12-17)

Art bible E3, host only, pinned at `998f1b6`, Harness2 on Step 5 preview, output `build/m3i-run/`.
Before it, L3 and L4 frames were byte-identical
(`72fe0b5591da7515 9aa1315f47d42c19 ec06216575e53654`), every run logging `shaders=5 pipelines=5`.

- D160: `RenderLook` gains `lit`, 1 only for `COLOUR TRUE` with `SHADE PIXEL_LIGHT` (L4).
- D161: `VS_iso.vert` outputs the world position; new `FS_lit.frag` lights each pixel with a fixed
  top-left key light over an ambient term of 0.25, in linear light with exact sRGB conversions,
  the normal from the world position's derivatives; six shaders, C21's ceiling.
- D162: two lit pipelines (the twins of `PIPE_FLAT` and `PIPE_NOCULL`), created at startup only
  for a lit profile; the log reads `shaders=6 pipelines=7` for L4.
- D163: a debug-only `--plant-key-off` (ambient only).
- D164: a t-look check of the lit flag and lavapipe-only render gates: default, L1, L2, L3
  unchanged; L4 lit frames deterministic; no pixel darker than the key-off frames, at least 20 %
  brighter; a wall box reads top > left > right.

- Run and review ([record](../../raw/reviews/2026-12-17-m3i-l4-key-light-run-review-and-commit.md)):
  Opencode timed out with the report half written; its census FAIL lines were stale or path-only.
  Review fix: the lit rule now lives once as `look_is_lit`, so a broken rule fails t-look.
  L4 renders at `shaders=6 pipelines=7`, `validation_messages=0`; L1–L3 frames unchanged; against
  key-off 0 pixels darker, 37.9% brighter. `dFdx`/`dFdy` in the Vulkan4AROS interpreter: answered in M3j below.

## M3j — up to four L4 point lights (committed `8305535`)

Art bible §2.1 and E3, host only, pinned at `fca4759`, Harness2 on Step 5 preview, output
`build/m3j-run/` ([prompt](../../raw/dispatch/2026-12-17-m3j-l4-point-lights-prompt.md)).

- D165: `RenderLook` gains `points`, from a new `look_point_lights` helper (the profile's point
  count when lit, else 0).
- D166: four point lights in the M0 scene, fixed positions and colours, radius 4.0.
- D167: the uniform gains the light positions, colours and a count, the smaller of the scene's
  lights and the profile's; only FS_lit reads them.
- D168: FS_lit adds each point light's diffuse term after the key term, windowed inverse-square.
- D169: t-look checks and lavapipe-only gates: L1–L3 and default unchanged; an L4 profile with 0
  points gives exactly M3i's L4 frames; light only adds; the cap orders 0 < 1 < 4 points; a light
  brightens only its own corner.
- **Review (2026-12-17):** the run timed out with only `S0.pin PASS` in the census. The left patch
  ignored the profile's count (`want = LOOK_MAX_POINT_LIGHTS`, a planted bug left in place); fixed to
  use `r.look.points`. Gates: `t-look checks=1022 fails=0`, 72 HASH lines identical, L1–L3 and
  default frames unchanged, L4 with 0 points equals M3i's L4, 4 points make 0 pixels darker and
  12.3% brighter, sums rise 0 < 1 < 4, one light stays local, AROS and audit pass. The lights are
  faint at the prompt's values (median gain 3, largest 62), a data tuning item for the L4 test room.
  The `dFdx`/`dFdy` question is answered: the Vulkan4AROS VM supports derivatives since 2026-09-13
  ([review](../../raw/reviews/2026-12-17-m3j-l4-point-lights-run-review-and-commit.md)).

## M3k — L4 alpha-blend transparency (committed `6489557`, 2026-12-17)

Art bible §2.1 and E3, host only, pinned at `4ea7721`, Harness2 on Step 5 preview, output
`build/m3k-run/` ([prompt](../../raw/dispatch/2026-12-17-m3k-l4-alpha-blend-prompt.md)).

- D170: `RenderLook` gains `alpha`, from a new `look_alpha_blend` helper (`TRANSP ALPHA`).
- D171: one more pipeline, `PIPE_ALPHA`: FS_dither with blending on and depth writes off, built
  only for an alpha profile; L4 logs `shaders=6 pipelines=8`.
- D172: FS_dither outputs the alpha instead of discarding when a push constant says so.
- D173: under alpha, dither draws come after all opaque draws; two debug-only plants,
  `--plant-alpha-off` (the old path) and `--plant-alpha V` (the Kitty's opacity).
- D174: t-look checks and lavapipe-only gates: L1–L3 and default unchanged; the old path gives
  M3j's L4 frames; alpha 1 and 0 equal the old path byte for byte; the default frame is their
  average within 1 per channel; only the Kitty's pixels change.
- The prompt is smaller after two timeouts, and a new gate checks that no deliberate bug is
  left in the live tree.
- Run and review ([record](../../raw/reviews/2026-12-17-m3k-l4-alpha-blend-run-review-and-commit.md)):
  Opencode finished with 18 of 20 gates; S-one and S-half failed because D171's depth-write-off let
  the 9-box Kitty's hidden faces blend. The review added a depth pre-pass pipeline, `PIPE_ALPHA_Z`,
  so only each pixel's nearest see-through surface blends; L4 now logs `shaders=6 pipelines=9`.
  Every render gate then passed (S-half largest error 0.5). Open: overlapping separate see-through
  objects show only the front one.
- **Dell, 2026-12-17** ([record](../../raw/reviews/2026-12-17-m3k-gates-on-the-dell.md)): the
  test binaries ran from `RAM:m3k`; every suite `fails=0`, `t-look checks=1028`;
  `CENSUS h7 pass=87 fails=0 blocked=2`. The render gates need the engine, not yet run there.

## M3l — L4 soft fog (committed `256257a`, 2026-12-18)

Art bible §2.1, §2.3 and E3, host only, pinned at `a16b291`, Harness2 on Step 5 preview, output
`build/m3l-run/` ([prompt](../../raw/dispatch/2026-12-17-m3l-l4-soft-fog-prompt.md)).

- D175: `RenderLook` gains `fog`, from a new `look_fog` helper (the FX FOG bit on a lit profile).
- D176: the M0 scene carries one fog setting (sRGB `0.72, 0.76, 0.80`, amount `0.45`,
  `d_near 9.0`, `d_far 1.0`); `update_ubo` copies it into the uniform, which grows from 736 to
  768 bytes.
- D177: FS_lit mixes each lit pixel toward the fog colour by its distance from the viewer, in
  linear light. No new shader or pipeline; the textured quad, the see-through Kitty and the UI
  are not fogged.
- D178: t-look checks and lavapipe-only gates: L1–L3 and default unchanged; an L4 profile without
  FOG equals M3k's L4; every changed pixel moves toward the fog colour; the far top third changes
  more than the near bottom third; the Kitty's pixels are unchanged.
- Why now: the art bible's cut order for a slow L4 frame starts with "bloom and fog", so fog must
  exist and be switchable before the L4 test room is timed.
- Review ([record](../../raw/reviews/2026-12-18-m3l-l4-soft-fog-run-review-and-commit.md)): the run
  finished in time, `CENSUS chain ok gates=19 pass=19 fails=0 blocked=0`; no change was needed.
  The re-run agrees: L4 `45a3ed6eb43ad9b2 7707180b160f4151 035beb07d58bb88a` with `fog=1`, L4
  without FOG equals M3k's L4, 0 channel values outside the fog bound, changed pixels 22710 in
  the far top third against 3115 in the near bottom third, 0 opaque-Kitty pixels moved.
- Open: fog for the see-through Kitty, the textured quad and the UI; the Kitty stands out darker
  in the far haze.
- **Dell, 2026-12-18** ([record](../../raw/reviews/2026-12-18-m3l-gates-on-the-dell.md)): the
  test binaries ran from `RAM:m3l`; every suite `fails=0`, `t-look checks=1034`;
  `CENSUS h7 pass=87 fails=0 blocked=2`. The render gates need the engine, not yet run there.
- **The engine on the Dell, 2026-12-18** ([record](../../raw/reviews/2026-12-18-engine-on-the-dell-at-m3l.md)):
  `build/aros/kitty` at `256257a`, headless, 300 frames each, upstream `vulkan.library` and
  `llvmpipe (LLVM 20.1.0, 256 bits)`. Default, L3 and L4 all `rc=0`, `validation_messages=0`;
  L4 logs `lit=1 points=4 alpha=1 fog=1` and `shaders=6 pipelines=9`. Frames are not
  byte-identical to host lavapipe (LLVM 23.1.5): 0.07% (L3, L4) or 0.09% (default) of pixels differ, in small clusters
  where two surfaces meet. L4 took 15739226 µs for 300 frames, about 52.5 ms a frame, over the
  40 ms baseline; default about 7.3 ms, L3 about 10.9 ms.
- **Windowed on the Dell, 2026-12-18** ([record](../../raw/reviews/2026-12-18-engine-windowed-on-the-dell-at-m3l.md)):
  10 seconds per look on the Dell's screen, all `rc=0`, `validation_messages=0`, a 320x256
  window. Frames shown: default 432, L3 438, L4 168 (about 17 a second).

## M3m — the L4 cut ladder (committed `97be537`, 2026-12-18)

Art bible §2.3 and E3, host only, pinned at `d022fb3`, Harness2 on Step 5 preview, output
`build/m3m-run/` ([prompt](../../raw/dispatch/2026-12-18-m3m-l4-cut-ladder-prompt.md)).

- Why now: on the Dell L4 took about 52.5 ms a frame headless, over the 40 ms baseline; §2.3's
  first three cuts are already expressible as profile data.
- D179: three shipped profiles, `data/look/l4c1.klook` (FX POOLS), `l4c2.klook` (also LIGHTS 1 1)
  and `l4c3.klook` (also RES BASE 480x384).
- D180: the BENCH line also names its look (`internal`, `lit`, `points`, `alpha`, `fog`).
- D181: t-look checks that each cut changes only its own fields ("never cut readability").
- D182: `tests/perf/l4_ladder.sh` for the host and `tests/perf/l4_ladder.aros` for the Dell.
- Host `ms_med` before the round, with scratch profiles: L4 6.466, cut 1 5.758, cut 2 4.686,
  cut 3 3.076. Step 4 (fewer triangles) is not in M3m; the shipped cut is the owner's call after
  the Dell run.
- Run and review ([record](../../raw/reviews/2026-12-18-m3m-l4-cut-ladder-run-review-and-commit.md)):
  Opencode's run stopped after 45 messages on an inference connection error with only D179 and
  D180 written; on the owner's word D181 and D182 were finished in review. `t-look checks=1058
  fails=0`, frames match the pins, host ladder `ms_med` 6.497 / 5.760 / 4.682 / 3.075, plants
  (a)-(c) caught, (d) caught only by reading the names. The Vulkan4AROS audit at `927da0ee` shows 1
  error in its own Phase 4b3n, not Kitty's. Next: the Dell ladder run, then the owner picks the cut.
- **Dell ladder, 2026-12-18** ([record](../../raw/reviews/2026-12-18-l4-cut-ladder-on-the-dell.md)):
  `ms_med` L4 46.790, cut 1 41.684, cut 2 29.229, cut 3 18.740 (LLVM 20.1.0, all rc 0,
  `validation_messages=0`). Against the 40 ms baseline, L4 and cut 1 miss it; cut 2 is the first
  step that meets it. Owner, 2026-12-18: no cut ships; "We shouldn't optimize for the Dell".
  L4 stays full, and graphics settings plus an in-game settings menu let the player lower it
  ([decision](../../raw/project/2026-12-18-settings-menu-decision.md)).

## M3n — graphics settings (committed `35f2f8b`, 2026-12-18)

Engine design §4.15 and the owner's 2026-12-18 decision, host only, pinned at `985944f`, Harness2
on Step 5 preview, output `build/m3n-run/`
([prompt](../../raw/dispatch/2026-12-18-m3n-graphics-settings-prompt.md),
[decision](../../raw/project/2026-12-18-settings-menu-decision.md)).

- D183: `src/settings/` with `settings_default`, `settings_parse` and `settings_load`, reading
  `Kitty/Fog`, `Kitty/PointLights` and `Kitty/Resolution`; a bad value keeps the default and logs
  `settings_bad`.
- D184: `look_apply_settings` only lowers a profile; reduced resolution applies only to L4's
  window-resolution profile.
- D185: the engine applies the settings to `--look`. D186: `tests/t-settings.cpp`.
- Gates: no setting leaves every frame as it is; the three settings reproduce the cut profiles'
  frames exactly; L1-L3 never move. The menu itself is M3o.
- Runs and review ([record](../../raw/reviews/2026-12-18-m3n-graphics-settings-run-review-and-commit.md)):
  two Step 5 launches died on inference connection errors, `nvidia/qwen/qwen4-35b-a3b` was
  "Model unavailable", and a Nemotron 3.5 Lightning run stopped with t-settings failing and no
  gates. The re-dispatch on Step 5, with those defects listed in the prompt, passed 16 of 16; the
  review re-ran the gates (`t-settings checks=146 fails=0`, the three settings reproduce the three
  cut profiles' frames, L1-L3 unchanged) and only added final newlines.

## M3o — the original bitmap font, UI text and settings menu (committed `2d505e1`, 2026-12-19)

Owner decision 2026-12-18 (`settings/` module, an in-game settings menu opened with Esc) and
engine design rev 5 §3.2/§4.15, host lavapipe only, no AROS guest boot, pinned at `bf68cca`,
output `build/m3o-run/`.

- D187: an original 8x8 bitmap font, `src/ui/font.{h,cpp}`, covering printable ASCII 0x20..0x7E
  (95 glyphs; design source `build/m3o-run/font_design.py`), out-of-range/NUL maps to `?`; a
  128x48 RGBA8 atlas (16x6 cells, 24,576 bytes, white opaque glyphs on transparent black).
- D188: `settings_set(Settings&, Plat&, const char* key, const char* value)` with canonical
  `ON`/`OFF`, `0..4`, `FULL`/`REDUCED` spellings, `settings_key`/`settings_field`/`settings_value`/
  `settings_cycle`, and `pl_env_set` (Linux maps `Kitty/*` to `KITTY_*` and calls `setenv`;
  AROS `SetVar(..., GVF_GLOBAL_ONLY|GVF_SAVE_VAR)` after making `ENV:Kitty` and `ENVARC:Kitty`).
  Refused values log `settings_bad`, writes log `settings_set` or `env_write_failed`.
- D189: `src/ui/menu.{h,cpp}`: `Menu{open,sel}`, `menu_key` (Esc toggles, Up/Down wrap rows,
  Left/Right cycle the selected setting and report its field; closed ignores other keys),
  `menu_frame` builds 4 rects then glyph quads on a 320x256 logical grid, values right-aligned
  at x=262, clamped to `UI_QUAD_MAX=160`.
- D190: `shaders/FS_text.frag` and `PIPE_TEXT=9` (alpha-tested against the font atlas at binding
  2); masks widened to 15u, atlas uploaded and pipeline built only when a font view exists so
  the tier probe keeps its 5 pipelines and 2-binding layout/pool; `r_append_ui` appends rects
  (PIPE_UI) then glyphs (PIPE_TEXT) after scene geometry. Logs `shaders=6 pipelines=6` on
  default/L1-L3, `7/10` on L4 and the three cut profiles.
- D191: `src/app/main.cpp` drains `PEV_KEY` PLK_* presses into `menu_key`, logs `menu=open/close`,
  writes changed fields through `settings_set`; `--menu-open` starts open and pauses the sim
  (`ticks=0`); `run_seconds` redraws the paused state while open. Linux maps SDL scancodes,
  AROS maps `IDCMP_RAWKEY` (latching close).
- D192: `tests/t-menu.cpp` (`t-menu checks=105 fails=0`, twice byte-identical), linked with
  `font.o`, `menu.o`, `settings.o` only; registered in `tests`, `test` and `test-ubsan`.

Gates: `CENSUS chain ok gates=17 pass=17 fails=0 blocked=0` (`build/m3o-run/census.txt`,
`report.md`). `make test` 19 suites rc 0; `make test-ubsan` rc 0; kitty-lint rc 0; 72 HASH lines
byte-identical to `bf68cca`; ROOMS PASS (45); all eight look profiles' five frames each
byte-identical to the baseline, `validation_messages=0`; `--menu-open` frames deterministic
across runs and ticks=0 across all profiles, menu pixels confined to the panel; plants (a)-(e)
in copies all caught, source tree clean. `make aros` and six AROS test targets PASS, 12
`aros-gates` lines at `und=0 r12=0`; Vulkan4AROS audit at `34e730f5` still shows only its
pre-existing Phase 4b3n error.

## M3p — disk Boing! physics toy (committed `1f1cb0c`, 2026-12-19)

Owner decision 2026-12-18 (disk `Boing!` = FF #1121, Fred Fish disk), host lavapipe only,
no AROS guest boot, output `build/m3o-run/`.

- `src/disk/disk.{h,cpp}`: disk header (`DiskHeader` with CRC32, `Disk`, `BoingState`),
  `disk_load`/`disk_validate` (CRC32 payload integrity, header validation), `disk_tick`/
  `disk_render`. Boing! physics toy: Q16.16 fixed-point ball with gravity, elastic wall bounce
  (dampy=0), spin reversal on wall hit, `r_append_ui` UI quad rendering.
- `src/ui/menu.h` updated for `UiFrame`/`UiQuad` reuse; `src/app/main.cpp` wired
  `--menu-open` to start the disk instead of the settings menu; `make test`/`test-ubsan`
  register t-menu linked with `font.o` + `menu.o` + `settings.o` only.

Gates: `make test` 20 suites rc 0; `make test-ubsan` rc 0; `build/tools/kitty-lint src` PASS;
72 HASH lines byte-identical to `bf68cca`; `make aros` + six `aros-m*` targets PASS; Vulkan4AROS
audit 0 errors.

## M3q — in-engine cutscene player (part of M3o commit `2d505e1`, 2026-12-19)

Owner decision 2026-12-18 (engine design rev 5 §4.15 settings module), host lavapipe only,
no AROS guest boot.

- `src/seq/seq.{h,cpp}`: in-engine cutscene player with `seq_start`/`seq_tick`/`seq_skip`/
  `seq_hash`, `.kseq` parsing, cue track (SUB/CAM/LOOK/CLEAR).
- `tests/seq/seq_v0.kseq`, `seq_v0.log`, `seq_v0.room`: golden sequence for t-seq.
- `tests/t-seq.cpp`: `t-seq checks=133 fails=0`, replay path and skip path.

Gates: included in M3o census above (`gates=17 pass=17 fails=0 blocked=0`).

## M3r — the boot splash in the engine (dispatched 2026-12-21)

Dispatched to Opencode through Harness2 on `nvidia/stepfun-ai/step-5-preview`, pinned to
`a49787f`, host lavapipe only, no AROS guest boot ([prompt](../../raw/dispatch/2026-12-21-m3r-boot-splash-prompt.md)). The approved splash art (Kathy,
in every era) becomes `data/splash/l1..l4.ksplash`, packed by `tools/art/splash_eras.py --pack`
with PackBits (D205); `splash_decode` decodes it (D206); the renderer draws it full screen with no
new shader or pipeline (D207); `--splash FILE` shows it for 120 headless frames, or until fire,
Return or 10 seconds windowed, with the simulation paused, then the game starts from tick 0
(D208); t-splash tests the decoder against damaged files (D209). Without `--splash` every frame
must stay byte-identical. The Vulkan4AROS audit baseline is now clean: `0 error(s)` at `527ea2b8`.

- **Landed 2026-12-21** ([review](../../raw/reviews/2026-12-21-m3r-boot-splash-runs-review-and-commit.md)): Step 5 preview and
  Kimi timed out, Nemotron 3 Ultra was "DEGRADED", GLM 5.3 Flash wrote no code in 3 h. Three
  3-hour runs on `nvidia/qwen/qwen4-35b-a3b` did it in parts: D205/D206 (`d0ceec3`), D209
  (`0dc63a2`), D207/D208. Re-checked on lavapipe: frames 0 and 119 equal the decoded splash,
  frames 120/150/270 equal the no-splash frames 0/30/150, `t-splash checks=41 fails=0`,
  `CENSUS rooms pass=63 fails=0 blocked=0`, six AROS gates PASS. Review fix: the windowed splash
  end now latches, fire ends it, and keys no longer reach the menu or hub behind it. Committed
  `cf7a2f6`, merged as `321c82d`, pushed.

## M3s — `assets/` skin v0 (landed 2026-12-22)

Dispatched on `nvidia/qwen/qwen4-35b-a3b`, pinned to `16dd388` ([record](../../raw/reviews/2026-12-22-m3s-assets-skin-v0-run-review-and-commit.md)).
D210-D215: the `.kskin` mesh package and its loader, the built-in "Process 1" placeholder (the old
kitty geometry), the `kitty-skin` packer, `--skin FILE` (`skin_bad` on failure, placeholder kept).
Building each kitty at the origin changes L2-L4 frames by 1-6 pixels; those frames were measured
first and made the targets. One run of about 55 minutes, the first Qwen round with no
re-dispatch. Re-checked: frames match the targets, `process1.kskin` frames are byte-identical to
no skin, `t-assets checks=65 fails=0`, HASH76 equal, replays 44 OK,
`CENSUS rooms pass=63 fails=0 blocked=0`, six AROS gates PASS. Committed `337ac96`, pushed.

## M3t — the palette pass v0 (landed 2026-12-22)

Dispatched on `nvidia/qwen/qwen4-35b-a3b`, pinned to `9261d33`, host lavapipe only
([prompt](../../raw/dispatch/2026-12-22-m3t-palette-pass-prompt.md)): the last M3 list item not
built. Three era palettes `data/pal/ch1.kpal`, `ch2.kpal`, `ch3.kpal`, 32 slots each, the era
slots copied from the approved splash art (4, 16 and 24 colours), slots 24-31 the System's
colours (proposed values) (D216); `pal_check_splash` (D217); `kitty-pal --check` and
`kitty-pal --system`, `make palcheck` (D218); t-palcheck (D219). No engine change: frames must
stay byte-identical. Skins are out of scope (their colours are offsets). The Vulkan4AROS audit
baseline: `0 error(s), 0 warning(s)` at `2ff5e40e`.

- **Landed 2026-12-22** ([review](../../raw/reviews/2026-12-22-m3t-palette-pass-run-review-and-commit.md)):
  one run of about an hour, census 15/15. Re-checked: the splash art passes with `colours=4`,
  `colours=16`, `colours=23`; an off-palette L1 copy is caught at `x=170 y=58` (1901 pixels);
  frames unchanged; `t-palcheck checks=86 fails=0`; six AROS gates PASS. Committed `a910f97`.

## M3u — MUTEX Lock Pedestals (landed 2026-12-22)

The round the 2026-12-20 decision parked r24/r25/r35 for. Dispatched on
`nvidia/qwen/qwen4-35b-a3b`, pinned to `6f2c9a9`, host only
([prompt](../../raw/dispatch/2026-12-22-m3u-lock-pedestals-prompt.md)). The owner's rules: "Fire
takes, fire returns" and "Linked door opens"; a clone pressing fire on a held pedestal waits
there. Claude's choices: Kitty never waits, a finished or dead clone keeps its locks, the lowest
clone slot wins a freed lock. All new rules run only under `WF_LOCKS` (rooms with a pedestal),
so every existing hash must stay identical. D220-D226: representation, grammar
(`pedestal=x,y` on a mutex gate), lock rules, `lock_waits`/`lock_deadlock`, the solver's
`M_TAP`, t-sim deadlock cases, rooms r24_lock and r25_two_locks. The first launch failed in
h2run (the aros-architecture skill was never named in the tree's always-on text); fixed in
`0682d35` and relaunched.

- **Landed 2026-12-22** ([review](../../raw/reviews/2026-12-22-m3u-lock-pedestals-run-review-and-commit.md)):
  the run hit its 3-hour limit after writing all the code (four gates done). Four review fixes:
  `retry` refused on a mutex gate, a late-declaration pedestal check, dead clones leave the
  wait-for graph, the rooms-pending README line. Re-checked: `t-sim checks=143 fails=0`, 81 HASH
  lines identical, `CENSUS rooms pass=71 fails=0 blocked=0`, six AROS gates PASS. Committed
  `27265b6`.

> **Status: Outdated** (2026-12-22)
> The clone rules above hold in `src/sim/` but cannot be reached in play: a fire press ends a
> recording, and a second FORK overwrites the first clone. The tests fed clones directly and
> missed it. M3v fixed this (`afd4155`); see the next section.

## M3v — clones can use Lock Pedestals (landed 2026-12-23)

Dispatched on `nvidia/qwen/qwen4-35b-a3b`, pinned to `f13c030`, host only
([prompt](../../raw/dispatch/2026-12-22-m3v-clone-locks-prompt.md)). The owner's rule: "Hold fire ends it" — in rooms with pedestals a tap is
recorded and a half-second hold ends the recording; other rooms keep the press.

- **Three gaps:** the press that ends a recording, the slot reuse that overwrites the first
  clone, and a solver bug older than M3u that replays the wrong recorded thread after a FORK.
- **Lock rooms only:** all fixes run only under `WF_LOCKS`, so existing hashes must stay identical.
- **D227-D231:** the lock-room recording, the slot rule, the solver's recorded tap, t-session
  cases with a played two-clone deadlock, and the room r26_clone_lock (`PAR 126 3 1`).
- **Landed 2026-12-23** ([review](../../raw/reviews/2026-12-23-m3v-clone-locks-run-review-and-commit.md)):
  the run hit its 3-hour limit with the session code and tests written; Claude wrote the solver
  part and the room. 84 baseline HASH lines identical, 22 rooms pass. Committed `afd4155`.
- **r22 and r33** (`e2126fa`): with the solver bug fixed in every room, both solve with one fork.
  The owner chose lower PARs over a redesign: r22_fork_puzzle `PAR 154 2 1`, r33_join_merge
  `PAR 162 2 1`.
- **Open for the owner:** a real two-clone room needs a gate that asks for a set number of clones,
  a new rule.

## M3w — the engine plays a room (landed 2026-12-23)

Dispatched on `nvidia/qwen/qwen4-35b-a3b`, pinned to `a5e868f`, host only
([prompt](../../raw/dispatch/2026-12-22-m3w-engine-room-prompt.md)). It stays clear of the files of
M3v, which landed while it ran; its r22 and r33 reference values predate `e2126fa`.

- **D232-D236:** the engine's large state off the stack, `src/roomview/` (a room as flat greybox
  shapes, with pedestals, clones and wait lines), Space as fire, `--room FILE [--room-log FILE]`,
  and t-roomview. The key gate: 19 rooms replayed in the engine must reach their corpus hash.
- **Landed** ([review](../../raw/reviews/2026-12-23-m3w-engine-room-run-review-and-commit.md)): the run finished
  by itself; committed unchanged. All 22 rooms replayed in the engine reach their corpus hash.
  Live keys tested later the same day in the windowed loop on SDL's offscreen driver: r01 and r21
  can be won ([M3x prompt](../../raw/dispatch/2026-12-23-m3x-playable-rooms-prompt.md)). Not tested:
  a physical keyboard, and AROS.
- **Stack defect, fixed here:** on AROS `run_engine` needed 523,872 bytes; the startup check accepts
  262,144. The state now lives in one allocated `EngineState`.
- **Hub screen (from the code):** the hub path calls neither `r_draw` nor `r_overlay`, so it draws
  nothing. Open.

> **Status: Outdated** (2026-12-23)
> The hub draws since M4e ([M4 page](m4-implementation.md)).

- **Open for the owner:** r03, r06, r09, r10, r11 and r12 cannot be won from live input, because no
  gesture commits JUMP, FORBID, a plain mutex claim or a requester button.

> **Status: Outdated** (2026-12-23)
> The owner has decided the controls; M3z (below) built them.

## M3x — playable rooms (landed `b052eed`, 2026-12-23)

Dispatched on `nvidia/qwen/qwen4-35b-a3b`, pinned to `d8ea101`, host only
([prompt](../../raw/dispatch/2026-12-23-m3x-playable-rooms-prompt.md)). It takes the gaps the review of
M3w found.

- **D237, the preview:** while a FORK thread is recorded the picture stood still, so the player
  steered a clone nobody could see. The engine now draws a copy of the room in which the clone
  acts out the lines recorded so far; the Session and its World are never written.
- **D238, R starts the room again:** after a win, after a loss, and while recording.
- **D239:** `room_quads_max` counts the wall a cancelled requester adds.
- **D240:** `tools/gates.sh --update` writes no baseline when a gate failed.
- **Not in the round:** the six rooms that cannot be won from live input (see M3w).
- **Landed** ([review](../../raw/reviews/2026-12-23-m3x-playable-rooms-run-review-and-commit.md)): all 10
  gates pass, `t-roomview` has 218 checks. One review fix: letting go of R while the settings menu was
  open swallowed the next press. Not tried with a physical keyboard. R ran live on the Dell later on 2026-12-23 (see Real hardware).

## M3y — random play, t-fuzz (landed 2026-12-23)

Dispatched on the local `basalt/qwen4`, pinned to `3a4d6b3`, CPU only, beside M3x
([prompt](../../raw/dispatch/2026-12-23-m3y-random-play-prompt.md)).

- **D241-D243:** `tests/t-fuzz.cpp` plays every room with random and slightly changed key logs and
  checks walls, lock holders, the quad bound, equal results for equal keys, and rewind. A failure
  prints the room, seed and play that repeat it.
- **Defect found by the prototype, open:** rewinding after a JOIN gives a wrong World, because
  `restore_to_tick` replays only the World's own input log, not the join or the clones' lines. Not
  reachable in play today. The rule for the fix is the owner's.
- **The solver's minimum is not always the shortest:** r04_patrol can be won in 95 lines (log 101, PAR
  112), r26_clone_lock in 125 (log and PAR 126). The solver moves in whole cells.
- **Landed** ([review](../../raw/reviews/2026-12-23-m3y-random-play-run-review-and-commit.md)): all 10
  gates pass; 20,000 plays of each room without a failure. Two review fixes: a play now repeats alone
  exactly, and `--play K` works beyond `--plays`. Repeat a printed failure with
  `build/tests/t-fuzz --room NAME --seed S --play K`.

## M3z — room controls (landed 2026-12-23)

Dispatched on `nvidia/qwen/qwen4-35b-a3b`, pinned to `6d9b28b`, host only
([prompt](../../raw/dispatch/2026-12-23-m3z-room-controls-prompt.md)). Makes r03, r06, r09, r10, r11 and r12 winnable from the keys.

- **Owner decisions:** Forbid is "hold fire anywhere" (in rooms without a Fork gate); the requester is
  "left/right picks, fire confirms", Retry selected first.
- **D244-D245:** `Session::play` turns the gestures on for live play only, so replays keep their verbs. A
  press beside a plain mutex door claims it, any other press jumps, a half-second hold freezes.
- **D246-D247:** the "System Request" dialog; Retry starts the room again (`session_restart`); a frozen
  room has a border.
- **D248:** r10's Cancel closed the way to the goal, so only Retry won. The seal moves behind Kitty and the
  solver no longer offers Retry; the logs of r10, r12 and all_verbs change.
- **Prototype:** all six rooms are won by keys tick by tick; in the windowed loop all but r06, where the
  injected timing met the patrol.
- **Landed** ([review](../../raw/reviews/2026-12-23-m3z-room-controls-run-review-and-commit.md)): the Qwen run
  changed no file in 71 minutes and was stopped; the session finished it from the prototype. All 10 gates
  pass; all six rooms, r06 included, are won with injected keys in the windowed loop. Not tested: a
  physical keyboard, and the controls on AROS.
- **AROS harness script:** `run_m2.aros` lacked nine rooms (r21 to r26, r31 to r33); regenerated.
- **Open:** some test objects do not depend on `session.h` in the Makefile, so after a change to
  `Session` t-fuzz can report false rewind failures until a clean build.

> **Status: Outdated** (2026-12-23)
> Fixed in M4e, D252 ([M4 page](m4-implementation.md)).

## Real hardware: Dell E6320 (2026-12-10)

- The Dell runs ABI 1 and the ATCP agent (`e6320`), so the ABI-1 builds run on it as they are, with
  no boot. The M2 harness and `t-flowfield` ran from `RAM:kitty` through the spike server.
- `CENSUS h7 pass=64 fails=0 blocked=2`, `H7 PASS`: every HASH line of t-sim, t-snapshot, t-input,
  t-level, t-flowfield and the 14-replay corpus is identical to Linux; the flipped-bit known-bad
  MISMATCHes. The two BLOCKED lines are the STAMP lines, which only the lane runner writes.
- This is the first hash equality on a real CPU (M2 had shown it in QEMU), and the first run of the
  flowfield cases on AROS.

- **2026-12-15, M3e's gates:** all ten AROS test binaries ran from `RAM:m3e`, t-hub and t-seq for
  the first time. `CENSUS h7 pass=83 fails=0 blocked=2`, `H7 PASS`. t-hub and t-seq first failed
  every bad-fixture check (`fails=17`, `fails=25`): they capture the Guru line in
  `build/m3d/` or `build/m3e/`, or `/tmp`, none of which exists on a fresh guest. With those
  folders made, `t-hub checks=119 fails=0` and `t-seq checks=133 fails=0`.
  Fixed in `8a22b65`: both tests now make their own folders with `pl_make_dir`, and pass from a
  fresh `RAM:m3fix` with no build folder.
- **2026-12-16, M3f's gates:** eleven AROS test binaries from a fresh `RAM:m3f`, t-look for the
  first time (`t-look checks=353 fails=0`); every suite rc=0, t-hub and t-seq with no hand-made
  folders. `CENSUS h7 pass=87 fails=0 blocked=2`, `H7 PASS`: the four look hashes equal Linux. A
  `MakeDir` of 15 folders returned rc=0 but skipped the last one; make folders in smaller calls.
- **2026-12-16, M3g's gates:** the eleven AROS test binaries from a fresh `RAM:m3g`, every suite
  rc=0, `t-look checks=777 fails=0`; `CENSUS h7 pass=87 fails=0 blocked=2`, `H7 PASS`. The render
  gates were not run on the Dell; it has `LIBS:vulkan.library`.
- **2026-12-16, M3h's gates:** the eleven AROS test binaries from a fresh `RAM:m3h` with the
  palette fixtures, every suite rc=0, `t-look checks=1011 fails=0`; `CENSUS h7 pass=87 fails=0
  blocked=2`, `H7 PASS`. Folders made parents first, at most five per `MakeDir`, all present. The
  render gates need the engine, which has not run on the Dell.
- **2026-12-17, M3i's gates** ([record](../../raw/reviews/2026-12-17-m3i-gates-on-the-dell.md)):
  the eleven AROS test binaries from a fresh `RAM:m3i`, every suite rc=0, `t-look checks=1015
  fails=0`; `CENSUS h7 pass=87 fails=0 blocked=2`, `H7 PASS`. FS_lit has not run on the Dell.
- **2026-12-17, M3j's gates** ([record](../../raw/reviews/2026-12-17-m3j-gates-on-the-dell.md)):
  the eleven AROS test binaries from a fresh `RAM:m3j`, every suite rc=0, `t-look checks=1022
  fails=0`; `CENSUS h7 pass=87 fails=0 blocked=2`, `H7 PASS`. The point lights have not run on the Dell.
- **2026-12-23, gcc 16.2.0 and the rooms** ([record](../../raw/reviews/2026-12-23-gcc16-build-and-rooms-on-the-dell.md)): a fresh
  build of `ffa766c`, ten suites rc=0, `CENSUS h7 pass=102 fails=0 blocked=2`. The engine ran headless on
  lavapipe: r01, r22 and r26 end with the Linux hash and their 10 pictures are identical to Linux; the
  default and L4 looks differ in 71 and 221 to 223 pixels. In a window with injected keys, r01 was won,
  started again with R and won again. Not tested: the physical keyboard, a fork room won live, the `v4a` driver.

## M3c — port the AROS platform to upstream `vulkan.library` (done 2026-12-13)

The engine could not render on the Dell: it was built for the Vulkan4AROS loader, which no longer
exists here, and it read the wrong slot of the upstream library. M3c (D116–D120, host only,
`BOOTS GRANTED: 0`) ports it; rev 2 (2026-12-10) drops the Vulkan4AROS loader from Kitty, following
that project's decision to align with upstream. The owner released the hold on 2026-12-13 ("do
what needs to be done"), after measuring that Vulkan4AROS had retired `vulkan_loader.library`
(commit `e3e02306`) and already ran its own ported lane on the Dell. See [Upstream AROS Vulkan and the M3c port](../platform/upstream-aros-vulkan.md).

**The round.** With the standing M3a rules (git read-only, `aros-env.sh` for every AROS build, no
guest boot), the port was built: `cf_aros_gipa()` in the new `src/platform/aros/aros_wsi.{c,h}`
reaches `vkGetInstanceProcAddr` through the SDK's inline stub (LVO 30 — `mov -0xf0(%rax),%rax`),
the surface comes from Kitty's own Intuition window through `VK_AROS_surface`, and the instance
enables both `VK_AROS_surface` and `VK_KHR_surface`. `make aros` gates
`type=REL osabi=AROS abi=1 und=0 r12=0 (linked image 3; SDK glue exempt)`; the host gates are
untouched. The one departure from the dispatch: `libvulkan.a` is not linked, because its
autoinit would open the library at startup and define `VulkanBase` itself, taking the engine's own
open and the D37 failure path.

**The Dell run ("test it on the Dell").** Two real defects, both found and fixed: the instance
named only the retired loader's `VK_KHR_surface` (the loader faulted on
`vkCreateAROSSurfaceAROS`), and `intuition.library` — opened lazily, D25 — was still NULL when
`OpenWindowTags` ran, so the stub jumped through a NULL vector (a kernel alert; the log stopped
between `wsi: window=open` and `wsi: window=ok`). The final windowed run passes on the Dell with
`rc=0`, three frames, `surface=ok window_w=320 window_h=256`, `swapchain=320x256 images=2`,
`surface_destroy=aros_surface`. Lane lessons: redirect the run's log to the disk, not `RAM:` (a
crashed task holds its file; a reboot lost one log); each crash leaves a suspended task and a
queued requester until ATCPBIN degrades, and a reboot through the requester's "Reboot" button
clears them. Gate state after the fixes: `gates=11 pass=10 fails=1 blocked=0` — the FAIL is
`S0.pin` (HEAD `4cf223a` vs the round's `9c70df2` pin), moved by the owner's own commits.

## Open

- `t-save` on AROS waits for M3b (the M3a version needs a shell). The M4b Dell run (2026-12-14)
  ran the M3a t-save on the guest for the first time: `checks=156 fails=108`, from the
  `std::system("rm -rf … && mkdir -p …")` line M3b removes. The M3b t-save has not run on the
  Dell yet. The M3b t-save then ran on the Dell (2026-12-14, from the test worktree, before
  M3b was applied): `t-save checks=182 fails=0` on two runs in a row, rc=0, the save tree made
  from scratch with `CreateDir`. Scratch folders pile up across runs (no directory delete).
- M3b applied to `main` as `37c3532` on 2026-12-15 and pushed; gates re-run on `main` first
  (`t-save checks=182 fails=0`, `CENSUS rooms pass=42 fails=0 blocked=0`, `AROS-M3A PASS`).
- The renderer's tiering (lavapipe vs NVK) and golden images still run only on the host; the
  Dell run proves the platform path, not the render tiers.

- Hub v0 (the first reader of the flowfield), the cutscene player and the L4 test room are not
  started.

> **Status: Outdated** (2026-12-15)
> Hub v0's simulation is committed as `978ebd7` (M3d, above). The cutscene player and the L4
> test room are still not started.
- The AGENTS.md Fork/Join line is settled (2026-12-13, a stale line): the session wiring is
  M4a's first slice. See [Open owner questions](open-questions.md).

## See Also

- [M2 implementation status](m2-implementation.md)
- [Saves and settings](../engine/saves-and-settings.md)
- [Upstream AROS Vulkan and the M3c port](../platform/upstream-aros-vulkan.md)
- [Splat maps and flowfields (accepted delta)](../engine/splat-maps-and-flowfields.md)
- [opencode dispatch lessons](opencode-dispatch-lessons.md)
