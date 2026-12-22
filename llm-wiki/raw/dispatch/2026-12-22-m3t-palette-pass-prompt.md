# M3t dispatch prompt: the palette pass v0

> Source: Docs/Development/dispatch/m3t_palette_pass_opencode_prompt.md (gitignored; this is the committed copy), dispatched in the Claude Code session
> Collected: 2026-12-22
> Published: 2026-12-22

On 2026-12-22 the owner asked to "dispatch the next most logical task to Opencode, same rules".
Of engine design rev 5 §12's M3 list (`assets/` skin v0, `ui/`, palette pass, save tree, disk
`Boing!`), only the palette pass was not built. M3t writes the three era palettes
`data/pal/ch1.kpal`, `ch2.kpal`, `ch3.kpal` (32 slots each; the era slots copied from the
approved splash art's own palettes, 4, 16 and 24 colours; slots 24-31 the System's colours,
proposed values), a pure checker `pal_check_splash` (D217), `kitty-pal --check` and
`kitty-pal --system` with a `make palcheck` target (D218), and a host test t-palcheck (D219).
No engine change. Skins are out of scope: their vertex colours are offsets added to a
scene-side base index. Clone stripe 5 is `255 102 0`, not the L1 orange `FF8800`, so the
System's slots don't hide off-palette L1 art.

Launch: tools/h2/h2_dispatch_launch.sh with --out build/m3t-run, model
nvidia/qwen/qwen4-35b-a3b (the model that delivered M3r and M3s), ref
9261d336c44dd6488d7a304957b4fd41959782a0, harvest build/m3t.

Baselines measured before the dispatch at `9261d33` (tree `cbd75f39`): `make test` rc 0 with 21
suites; 78 HASH lines; 44 replay checksums OK; `build/pal/m0.palbin` sha256
`269eddf781272125c4743befd042f62006b56699d501decd214dc4ae89772fc0`; the Vulkan4AROS audit at
`2ff5e40e`: `0 error(s), 0 warning(s)`. Claude's own decoder: each splash against its own era
palette has 0 off-palette colours; the l1 art against ch2 or ch3 has 2, the l3 art against ch1
or ch2 has 21; the first `FF8800` pixel of l1 is at x=170, y=58 (1901 such pixels).

The prompt as dispatched:

# opencode prompt — Kitty: Core Awakening, **M3t** (host only: the palette pass v0 — the three era palettes as data and a `kitty-pal --check` that rejects off-palette art) (2026-12-22)

## Owner authorization (read first — opencode never edits this block)

    PHASE: M3t (host only). Engine design rev 5 §12 lists the "palette pass" as part of M3, and
           §4.13 says `kitty-pal` "rejects off-palette art". Art bible v2a §3.2 fixes the 32-slot
           map (0..23 the chapter, 24/25 Guru red/black, 26..30 clone stripes, 31 UI focus), §3.3
           the era colours, §10 the build-time check ("L1–L3: kitty-pal rejects off-palette vertex
           colours and textures"). Today data/pal/ holds only m0.kpal (the M0 debug colours) and
           kitty-pal only compiles. M3t writes the three era palettes ch1/ch2/ch3 from the
           approved splash art's own palettes, adds the check, and checks the committed splash
           art with it. No engine change: every frame stays byte-identical.
    BOOTS GRANTED: 0
    LANE: none. Nothing in this round starts an AROS guest, writes to ~/Work/lanes/, or talks to a
           spike server.
    GPU: host lavapipe only, always selected with
           VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.json on every command that creates a
           Vulkan instance. Never run anything on the NVIDIA or the AMD (RADV) driver; never
           unset or widen VK_DRIVER_FILES. If lavapipe can't run in the sandbox, the render gates
           are BLOCKED (never PASS) and the rest of the round goes on.
    WRITE: ~/Work/Kitty/ — the repo at HEAD 9261d33 (tree hash pinned in script 0), only:
           data/pal/ch1.kpal, data/pal/ch2.kpal, data/pal/ch3.kpal (new, D216);
           tools/pal_check.h, tools/pal_check.cpp (new, D217); tools/kitty-pal.cpp (D218);
           tests/t-palcheck.cpp (new, D219); Makefile (additive only: the pal_check object, its
           link into kitty-pal, the `palcheck` target and its .PHONY entry, the t-palcheck
           target, and t-palcheck in TESTS, `test` and `test-ubsan`). Every other file this round
           writes goes under build/m3t/ (reports, logs, frames, plants, scratch).
    DO NOT EDIT: everything else, in particular src/ (all of it), shaders/, data/look/,
           data/splash/, data/skins/, data/pal/m0.kpal, tools/art/, tools/pal_parse.*,
           tools/look_parse.*, tools/kitty-lint.rules, every existing test and fixture directory
           (tests/t-*.cpp other than the new t-palcheck.cpp, tests/pal/, tests/look/,
           tests/rooms/, tests/replays/, tests/golden/, tests/skins/, …), ~/Work/Kitty/Docs/,
           ~/Work/Kitty/llm-wiki/, README.md, LICENSE, every existing build/<round>/ directory.
    BUILDS: host g++ through the repo Makefile. The AROS cross-build only through the Makefile, with
           the toolchain from the environment (`. Docs/Development/aros-env.sh`); compile and link
           only, never run on a guest.
    RUN: the repo's binaries and tests; build/linux/kitty only with --headless and the lavapipe
           VK_DRIVER_FILES above; build/tools/kitty-pal; the gates below exactly as specified;
           read-only shell commands; small analysis scripts you write under build/m3t/ (Python 3
           standard library only, run with `python3 -I -B`); the Vulkan4AROS audit script
           (S-v4a) exactly as specified.
    VULKAN4AROS REPO, ~/Work/aros-up/, ~/Work/Opencode/, ~/.claude/: READ-ONLY.
    GIT: read-only (status, log, show, diff, rev-parse, ls-files, archive into build/m3t/). No
           commit, reset, checkout, restore, switch, branch, stash, tag, merge, rebase, push, or
           anything that moves HEAD, the index or a ref, for any reason. The owner commits after
           review.
    PACKAGES: install nothing. WEB: read-only research allowed; post nothing, download no binaries.

Don't ask for, infer, widen or grant any authorization yourself. If the work seems to need
something outside this block, stop that item, mark it FAIL or BLOCKED, and list it in the report.

## Time budget (read this first)

Harness2 stops the run at 3 hours. M3s finished in under an hour with this shape; keep it:

- **No baseline build.** The baselines are files, measured by Claude at `9261d33`:
  `Docs/Development/dispatch/m3t_base/hash_lines.txt` (the 78 sorted HASH lines of every suite
  that prints them, t-assets' two included) and `Docs/Development/dispatch/m3t_base/
  replays.sha256` (checked from inside `tests/replays/`). Don't build `build/m3t/base/`.
- **Reading: at most 15 minutes before the first edit**, and only what the design deltas touch.
- In W0, write `build/m3t/report.md` as a skeleton with all seven section headings; fill each
  section the moment its material exists.
- Write each gate's census line into `build/m3t/census.txt` as soon as the gate finishes. When a
  gate is re-run, **replace** its line; never leave an old FAIL next to a new PASS.
- Compare HASH lines and file hashes only, never make's `Entering directory` lines or paths.
- **Plants run only in a copy** (`build/m3t/plant/<name>/`, made with `git archive` plus `cp` of
  your changed files, or `cp -a` of the tree), never in the live tree. Gate S-clean checks it.
- **Every engine run sets its settings explicitly**: start each command with
  `env -u KITTY_FOG -u KITTY_POINTLIGHTS -u KITTY_RESOLUTION`.
- Write no backup or scratch file outside `build/m3t/`. Edit the Makefile with small, exact,
  additive edits and check that `git diff Makefile` shows only additions.
- Order: S0.pin; D216, D217, D219 and S-host/S-palcheck-test; D218 and S-tools, S-pal, S-off,
  S-system; S-ubsan, S-lint, S-hash, S-frames; plants (a) and (c) first, (b) and (d) if time is
  left; S-clean, S-aros, S-v4a; census and report.

## Required reading and tools (list each in report section 7)

1. **Skills.** Read and follow every relevant skill in `~/.claude/skills/`, at least:
   `karpathy-guidelines/SKILL.md`, `karpathy-llm-wiki/SKILL.md` (how to query the wikis),
   `aros-development/SKILL.md` (S-aros) and `aros-audit/SKILL.md` (S-v4a). If your client loads
   skills itself, use it; otherwise read the files.
2. **The Kitty llm-wiki** (`llm-wiki/` in the repo, read-only): start at `wiki/index.md`; read the
   M3h and M3s sections of `wiki/process/m3-implementation.md` and
   `wiki/process/opencode-dispatch-lessons.md`. In the raw sources read art bible
   `raw/game-design/2026-10-31-art-bible-v2a.md` §3.2, §3.3 and §10, and engine design
   `raw/engine-design/2026-10-30-engine-design-rev5.md` §4.13 (`kitty-pal`).
3. **The Vulkan4AROS llm-wiki** (`~/Work/projects/Vulkan4Aros/llm-wiki/`, read-only): start at
   `index.md`; consult it for the AROS build facts S-aros relies on. Report what you used with
   file and line, or say it records nothing relevant. Where it and this prompt disagree, stop and
   report.
4. **The code you build on**: `tools/kitty-pal.cpp`, `tools/pal_parse.{h,cpp}` (the `.kpal`
   grammar: `PAL name`, `N count`, `C index r g b`), `tools/look_parse.h` (`look_parse_file`),
   `src/include/look.h` (`LookProfile`: `level`, `colour`, `palette`; `LookPalette`,
   `pal_check`, `pal_encode`), `src/include/splash.h` (`splash_decode`, `SplashInfo`),
   `data/pal/m0.kpal` (the file style), `data/look/l1.klook`..`l3.klook`, `tests/t-splash.cpp`
   (the style of a host test), the Makefile rules for kitty-pal, `build/pal/%.palbin`, t-look,
   t-splash and `test-ubsan`.
5. **Internet research only where the wikis and sources fall short.** Cite each fact you rely on.
6. **The Vulkan4AROS audit script** (gate S-v4a below).

## What this task is

- Three era palettes as data, each a full 32-slot table (D216).
- A pure host-side checker: does every pixel of a `.ksplash` use only its era's slots or the
  System's slots (D217)?
- `kitty-pal --check` and `kitty-pal --system` on the command line, and `make palcheck` (D218).
- A host test, t-palcheck (D219).

No engine, shader, renderer, sim, look or asset-format change. `.kskin` vertex colours are
offsets added to a scene-side base index (M3s D213), so they can't be checked against a palette
yet: skins are out of scope this round (say so in the report, nothing more).

## Verified facts (measured 2026-12-22 — don't re-derive, don't contradict)

| Fact | Measured |
|---|---|
| Repo | `~/Work/Kitty`, `main` at `9261d33` (tree `cbd75f39`), clean. |
| Host gates at HEAD | `make shaders linux tools` rc 0; `make test` rc 0, 21 suites, each `rc=0`; 78 HASH lines (`m3t_base/hash_lines.txt`); `sha256sum -c m3t_base/replays.sha256` inside `tests/replays/`: 44 OK; `build/pal/m0.palbin` sha256 `269eddf781272125c4743befd042f62006b56699d501decd214dc4ae89772fc0`. |
| Headless frames at HEAD | `build/linux/kitty --headless --frames 300 --dump 0,30,150,299 --out DIR [--look build/look/lN.lookbin]`, rc 0, `validation_messages=0`, `kitty_tris=648`. sha256 prefixes of frames 0/30/150/299: default `878c26097f01fc0c 107a3610eb71819a 43998564db836431 1934b465645ac710`; l2 `f2108fdf2f6d3ee0 b471796a113d7599 8608a5863ea0ab71 5ed26c61c9326524`. |
| Look profiles | `data/look/l1.klook` `LOOK 1`, `COLOUR PALETTE 4`; `l2.klook` `LOOK 2`, `COLOUR PALETTE 16`; `l3.klook` `LOOK 3`, `COLOUR PALETTE 24`; `l4*.klook` `COLOUR TRUE`. |
| The splash art's palettes | `data/splash/lN.ksplash` header: magic(4) version(1) level(1) width(2) height(2) ncolours(2), then 3*ncolours RGB. l1: 320x256, 4 colours; l2: 640x256, 16; l3: 640x512, 24 (23 used); l4: 640x512, direct RGB. The palettes in file order, which D216 copies exactly: **l1** `0055AA FFFFFF 000022 FF8800`; **l2** `AAAAAA 000000 FFFFFF 6688BB CCCCCC 777777 E07020 9A3A10 FFB060 FFD840 E890A0 8A2030 445588 3A3850 C08018 5A1C0C`; **l3** `959595 7B7B7B AFAFAF 000000 FFFFFF 3B67A2 AA907C FFA997 15131C 2B2838 474360 7A2C10 B8501A E8782A FFB868 FFD23C B48A14 E68C9A 7E2230 5A5A5A 6A92CA 5E5A7E D8D8E0 F6D2D8`. |
| What the check must find (Claude's own decoder) | With D216's palettes: l1 vs ch1, l2 vs ch2, l3 vs ch3: 0 off-palette colours. l1 art against ch2's or ch3's allowed set: 2 off colours; l3 art against ch1's or ch2's: 21. In l1 the first pixel of colour `FF8800` in row order is at x=170, y=58 (1901 such pixels). |
| AROS build | `. Docs/Development/aros-env.sh`; `make aros` rc 0; `make aros-m2 aros-m3a aros-m4a aros-m3d aros-m3e aros-m3f` → six `PASS` lines, every `aros-gates:` line `und=0 r12=0`. |
| Vulkan4AROS audit | `bash ~/Work/projects/Vulkan4Aros/scripts/aros_audit.sh`, Vulkan4AROS at `2ff5e40e`: rc 0, `Audit complete: 0 error(s), 0 warning(s)`. The sandbox denies `cd` into that directory; run it by full path. If it can't run, the gate is BLOCKED. |

## Design deltas (D216–D219 are new — implement exactly; list them in the report)

**D216 — the era palettes.** New `data/pal/ch1.kpal`, `ch2.kpal`, `ch3.kpal`, in m0.kpal's
style (a comment header naming art bible v2a §3.2/§3.3 and saying the era slots are the approved
splash art's palette), names `ch1`, `ch2`, `ch3`, each `N 32` with all 32 `C` lines:

- slots `0..E-1`: the era palette of the same level, in the file order of the "splash art's
  palettes" fact (E = 4 for ch1, 16 for ch2, 24 for ch3), hex converted to decimal;
- slots `E..23` (ch1 and ch2 only): `0 0 0` — unused;
- slots 24..31, identical in all three files (the System's colours; proposed, our own values):

```
C 24 221 17 17     ; Guru red
C 25 0 0 0         ; Guru black
C 26 0 204 204     ; clone stripe 1
C 27 221 68 221    ; clone stripe 2
C 28 238 221 0     ; clone stripe 3
C 29 34 187 68     ; clone stripe 4
C 30 255 102 0     ; clone stripe 5
C 31 255 238 136   ; UI focus
```

`make build/pal/ch1.palbin` (and ch2, ch3) through the existing pattern rule: rc 0,
`kitty-pal name=chN entries=32 bytes=132`.

**D217 — `tools/pal_check.{h,cpp}`.** Host only, pure (no platform header; no file I/O; the
caller passes bytes):

```cpp
enum PcErr : u8 { PC_OK = 0, PC_PROFILE, PC_SLACK, PC_DECODE, PC_LEVEL, PC_OFF };
const char* pc_err_name(PcErr);   // "ok", "profile", "slack", "decode", "level", "off"
struct PcResult { PcErr err; u32 x, y; u8 rgb[3]; u32 off_pixels; u32 colours_used; };
// Checks one .ksplash against an era palette. era_n is the profile's palette count and
// level its level. Allowed colours: slots 0..era_n-1 and 24..31 of pal.
PcResult pal_check_splash(const LookPalette& pal, u32 era_n, u8 level,
                          const u8* data, size_t n);
// True when slots 24..31 of a and b are equal.
bool pal_same_system(const LookPalette& a, const LookPalette& b);
```

In this order, the first failure wins:

1. `era_n` outside 1..24 → `PC_PROFILE` (a true-colour profile is passed as 0 by the caller).
2. `pal.n != 32`, or any of slots `era_n..23` not `0 0 0` → `PC_SLACK`.
3. `splash_decode` fails (decode into a buffer of 640*512*4 bytes: a `static` array or a
   `std::vector` — this is host code) → `PC_DECODE`.
4. the decoded level differs from `level` → `PC_LEVEL`.
5. any pixel's RGB not equal to an allowed colour → `PC_OFF`, with `x`, `y`, `rgb` of the
   **first** such pixel in row order (y outer, x inner) and `off_pixels` the count of all of them.

On `PC_OK`, `colours_used` is the number of distinct RGB values in the image. Every pixel is
checked, the last row and column included.

**D218 — `kitty-pal`.** Keep `kitty-pal IN.kpal OUT.palbin` exactly as it is (same output, same
rc; `build/pal/m0.palbin` stays byte-identical). Add:

- `kitty-pal --check LOOK.klook PAL.kpal ART.ksplash...` — parse both texts with
  `look_parse_file`/`pal_parse_file` (their Guru line and rc 1 on refusal); era_n is the
  profile's palette count, or 0 for `COLOUR TRUE`; for each art file print exactly one line:
  `palcheck ok art=<path> level=<l> colours=<n>`, or
  `palcheck off art=<path> x=<x> y=<y> rgb=<rrggbb lowercase hex> pixels=<off_pixels>`, or
  `palcheck bad art=<path> reason=<pc_err_name>` (an unreadable file: `reason=read`).
  rc 0 only when every line is `ok`, else rc 1.
- `kitty-pal --system A.kpal B.kpal...` (at least two) — `palsystem ok files=<n>` and rc 0 when
  every file's slots 24..31 equal the first's; otherwise `palsystem diff file=<path>
  slot=<first differing slot>` and rc 1.
- Anything else prints the usage line (all three forms) and rc 2.
- Makefile `palcheck` (in `.PHONY`): builds kitty-pal and the three palbins, then runs
  `--check data/look/l1.klook data/pal/ch1.kpal data/splash/l1.ksplash`, the same for l2/ch2 and
  l3/ch3, and `--system data/pal/ch1.kpal data/pal/ch2.kpal data/pal/ch3.kpal`; fails on the
  first non-zero rc.

**D219 — `tests/t-palcheck.cpp`.** A host test in the style of t-splash (its own `check`, a final
`t-palcheck checks=<n> fails=<n>` line, `PASS t-palcheck` / `FAIL t-palcheck`, rc 1 on any
failure), linked with `pal_check.o`, `splash.o`, `look.o`, `pal_parse.o` and whatever those
need (follow t-look's link line). In `TESTS`, `test` and `test-ubsan`. It prints
`HASH pal.ch1 <16 hex>`, `HASH pal.ch2 …`, `HASH pal.ch3 …` (the trailing FNV-1a 64 of each
palette's compiled record, from `pal_encode`). It checks:

- each chN.kpal parses, `n == 32`, slots 24..31 exactly the D216 values, slots `E..23` zero;
- `pal_same_system` true for every pair; false for ch1 against a copy with slot 25 changed;
- the committed splash art: l1/ch1/4, l2/ch2/16, l3/ch3/24 → `PC_OK`, `colours_used` 4, 16, 23;
- l1 art against ch1 with slot 3 set to `255 136 1` → `PC_OFF`, `x=170 y=58`, `rgb` `ff8800`,
  `off_pixels=1901`;
- l1 art with level 2 → `PC_LEVEL`; l4 art against ch3/24/level 4 → `PC_OFF` (true colour is
  never inside a 24+8 palette); era_n 0 and 25 → `PC_PROFILE`; ch1 with slot 10 set to
  `1 0 0` → `PC_SLACK`; l1 art truncated to 100 bytes → `PC_DECODE`;
- small in-memory `.ksplash` fixtures the test builds itself (level 1, 8x4, 4 colours, one
  PackBits literal run per row): all pixels slot 0 → `PC_OK`; one pixel at the **last** position
  (x=7, y=3) set to a colour not in ch1 → `PC_OFF` at `x=7 y=3`; one pixel set to slot 24's colour
  (Guru red) → `PC_OK` (the System's colours are allowed in every era).

## Work items

1. **W0** — script 0 (`build/m3t/s0.sh`): record HEAD and tree, check both equal the pins and that
   `git status --porcelain` is empty. Write the report skeleton.
2. **W1** — the reading (at most 15 minutes); fill report section 7.
3. **W2** — D216, D217, D219; S-host, S-palcheck-test.
4. **W3** — D218; S-tools, S-pal, S-off, S-system.
5. **W4** — the remaining gates, plants (in copies), S-clean, S-aros, S-v4a, the census, the
   report.

## Known-bad plants (each in its own copy under `build/m3t/plant/<name>/`, never in the live tree)

(a) the pixel loop stops one short (skips the last pixel) → t-palcheck FAILs (the x=7 y=3
fixture); (b) slots 24..31 are not allowed → t-palcheck FAILs (the Guru-red fixture);
(c) the slack check is skipped → t-palcheck FAILs; (d) `data/pal/ch2.kpal` slot 25 changed to
`0 0 1` → S-system FAILs (`palsystem diff … slot=25`). S-canfail needs (a) and (c); (b) and (d)
count when run.

## Acceptance gates (each output in `build/m3t/logs/<name>.out`)

| Gate | Command | PASS when |
|---|---|---|
| S0.pin | script 0 | HEAD `9261d33`, tree `cbd75f39…` recorded; tree clean at start (stops the round on FAIL) |
| S-host | `make test` | rc 0, every suite rc 0, t-palcheck among them (22 suites) |
| S-palcheck-test | `build/tests/t-palcheck`, run twice | rc 0, `fails=0`, both runs byte-identical |
| S-tools | `make tools` and `make build/pal/m0.palbin build/pal/ch1.palbin build/pal/ch2.palbin build/pal/ch3.palbin` | rc 0; m0.palbin sha256 equals the fact; three `entries=32 bytes=132` lines |
| S-pal | `make palcheck` | rc 0; three `palcheck ok` lines with `colours=4`, `16`, `23`; `palsystem ok files=3` |
| S-off | `kitty-pal --check` with: (1) l1.klook, a copy of ch1.kpal under build/m3t/ with slot 3 `255 136 1`, l1.ksplash; (2) l2.klook, ch2.kpal, l1.ksplash; (3) l3.klook, ch3.kpal, l4.ksplash; (4) data/look/l4.klook, ch3.kpal, l3.ksplash | each rc 1; (1) `palcheck off … x=170 y=58 rgb=ff8800 pixels=1901`; (2) `reason=level`; (3) `reason=level`; (4) `reason=profile` |
| S-system | `kitty-pal --system` on the three palettes, then on ch1 and a ch2 copy with slot 25 `0 0 1` | first rc 0 `palsystem ok files=3`; second rc 1 `palsystem diff … slot=25` |
| S-ubsan | `make test-ubsan` | rc 0, t-palcheck among them |
| S-lint | `build/tools/kitty-lint src` | rc 0 |
| S-hash | the sorted HASH lines of every suite, without t-palcheck's three; and `make replays` | equal to `m3t_base/hash_lines.txt`; after `make replays`, `git status --porcelain tests/replays` is empty and `sha256sum -c` of `m3t_base/replays.sha256` inside `tests/replays/` gives 44 OK |
| S-frames | `make shaders linux` and the lookbins; headless frames default and `--look build/look/l2.lookbin`; then `--look build/look/l1.lookbin --palette build/pal/ch1.palbin --frames 300 --dump 0,150` | default and l2 prefixes equal the fact exactly, `validation_messages=0`; the ch1 run rc 0, log `palette=ch1 n=32`, `validation_messages=0`; save its frame 0 as PNG under `build/m3t/png/` |
| S-canfail | plants (a) and (c) required, (b) and (d) when run | each FAILs its gate |
| S-clean | `git diff --stat` and `git status --porcelain` before and after the plants | identical, and no plant edit in the live tree |
| S-aros | `. Docs/Development/aros-env.sh && make aros aros-m2 aros-m3a aros-m4a aros-m3d aros-m3e aros-m3f` | `make aros` rc 0; six `PASS` lines; every `aros-gates:` line `und=0 r12=0` |
| S-v4a | `bash ~/Work/projects/Vulkan4Aros/scripts/aros_audit.sh` (read-only; temp files only under /tmp) | runs to its summary line with 0 errors; a new error is FAIL; if it can't run: BLOCKED with the reason, never PASS |

If lavapipe can't run in the sandbox, S-frames is BLOCKED with the error line; everything else
still runs.

`build/m3t/census.txt` lists one line per gate (the latest run only) and ends
`CENSUS chain ok gates=<n> pass=<n> fails=<n> blocked=<n>`.

## Report (`build/m3t/report.md`)

1. The census, copied from `census.txt`.
2. FAIL and BLOCKED gate lines, copied, nothing appended.
3. D216–D219 as implemented, one line each with file paths; line counts per file; the
   `palcheck`/`palsystem` lines of S-pal, S-off and S-system verbatim; the three `HASH pal.*`
   lines.
4. Each plant: what it changes, the gate it breaks, the FAIL line.
5. Files changed, from `git status --porcelain`, and the full `git diff --stat`.
6. Departures from this prompt: each one, or "none".
7. Reading and research (at most 40 lines): each skill read, each wiki article read (both wikis),
   each design source, web page or file relied on, with the fact it gave.

## Stop conditions

Stop the round and report when: script 0 fails; any step would need something outside the
authorization block; S-hash or S-frames' default/l2 prefixes show any change; the committed
splash art fails S-pal and you can't find the cause in your own change within 20 minutes (the art
is not yours to edit: report it); or a test exposes a defect in existing `src/` or `tools/`: keep
the test, mark FAIL, report the line; don't fix it.
