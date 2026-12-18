# M3m dispatch prompt: the L4 cut ladder (art bible §2.3 and E3)

> Source: Docs/Development/dispatch/m3m_l4_cut_ladder_opencode_prompt.md (gitignored; this is the committed copy), dispatched in the Claude Code session
> Collected: 2026-12-18
> Published: 2026-12-18

On 2026-12-18 the owner asked to "dispatch the next most logical task to Opencode, same rules".
The same day the engine at `256257a` ran on the Dell: L4 took 15739226 µs for 300 headless frames
(about 52.5 ms a frame) and showed 168 frames in 10 seconds windowed, over the art bible's 40 ms
baseline. Art bible §2.3's cut order is "bloom and fog", "point lights down to 1", "internal
resolution down to 480×384", "triangles down to the L3 budget"; the first three are already
expressible as profile data. M3m was chosen as that step: three shipped profiles
`data/look/l4c1.klook` (FX POOLS), `l4c2.klook` (also LIGHTS 1 1) and `l4c3.klook` (also RES BASE
480x384), named `ModernCut1..3` (D179); the BENCH line gains
` internal=… lit=… points=… alpha=… fog=…` (D180); t-look checks each cut changes only its own
fields (D181); a host ladder script `tests/perf/l4_ladder.sh` and a Dell script
`tests/perf/l4_ladder.aros` (D182). Step 4 needs a smaller scene and is not in M3m. Which step L4
ships with is the owner's decision after the Dell run.

Launch: tools/h2/h2_dispatch_launch.sh with --out build/m3m-run, model
nvidia/stepfun-ai/step-5-preview, ref d022fb364ac4e44d5a1a40d13bcbc7485c34bd32, harvest
build/m3m. Baselines measured before the dispatch at `d022fb3` (code identical to `256257a`),
with scratch profiles equal to the three cuts, headless lavapipe, all `validation_messages=0`:

- cut 1 `446acd7d0b5b5c02 02d4b86dbbf74b73 4088e34cfb2e59e1` (= M3k's L4), `points=4 … fog=0`;
- cut 2 `ad6c02ef27fc17c1 91d08dc0482afdc7 25b30cf2fe703c11`, `points=1 … fog=0`;
- cut 3 `109e40fa7eae19a4 c9097b726b4eb328 579d91260c71d445`, `internal=480x384`.

Host `--bench --frames 300` `ms_med` (Ryzen 7 9800X3D, LLVM 23.1.5): L4 6.466, cut 1 5.758,
cut 2 4.686, cut 3 3.076. The Vulkan4AROS audit at `8a97508b`: "All checks passed".

The gates: default and L1–L4 frames unchanged; each cut's frames equal the measured ones; each
BENCH line names its look and cut 3 is faster than L4; the ladder script prints four LADDER lines;
the Dell script follows the AROS shell rules. Plants (a)–(c) required, (d) reported.

The prompt as dispatched:

# opencode prompt — Kitty: Core Awakening, **M3m** (host only: the L4 cut ladder, art bible §2.3 and E3) (2026-12-18)

## Owner authorization (read first — opencode never edits this block)

    PHASE: M3m (host only). The owner asked on 2026-12-18 for "the next most logical task". On
           2026-12-18 the engine at 256257a (M3l) ran on the owner's Dell E6320 (AROS, upstream
           vulkan.library, llvmpipe LLVM 20.1.0): L4 took 15739226 µs for 300 headless frames
           (about 52.5 ms a frame) and showed 168 frames in a 10-second windowed run. Art bible
           §2.3: "If L4 misses the 40 ms baseline frame on lavapipe, cut in this order: 1. bloom
           and fog; 2. point lights down to 1; 3. internal resolution down to 480×384; 4.
           triangles down to the L3 budget." Steps 1–3 are already expressible as profile data.
           M3m ships them as three profiles, makes the benchmark line say which look it measured,
           and adds a ladder script for the host and one for the Dell, so the owner can measure
           the ladder on the Dell and decide. Step 4 needs a smaller scene and is not in M3m.
           Every existing frame and hash stays byte-identical.
    BOOTS GRANTED: 0
    LANE: none. Nothing in this round starts an AROS guest, writes to ~/Work/lanes/, or talks to a
           spike server. The Dell script (D182) is written and checked for syntax by reading only;
           Claude runs it on the Dell after review.
    GPU: host lavapipe only, always selected with
           VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.json on every command that creates a
           Vulkan instance. Never run anything on the NVIDIA or the AMD (RADV) driver; never
           unset or widen VK_DRIVER_FILES. If lavapipe can't run in the sandbox, the render and
           bench gates are BLOCKED (never PASS) and the rest of the round goes on.
    WRITE: ~/Work/Kitty/ — the repo at HEAD d022fb3 (tree hash pinned in script 0), only:
           data/look/l4c1.klook, data/look/l4c2.klook, data/look/l4c3.klook (new, D179);
           Makefile (D179: the three profiles join LOOK_BINS, additive only);
           src/benchmark/bench.cpp (D180: the BENCH line's new fields only);
           tests/t-look.cpp (D181, additive: new checks after the existing ones, no existing check
           or HASH line changed); tests/perf/l4_ladder.sh and tests/perf/l4_ladder.aros (new,
           D182). Every other file this round writes goes under build/m3m/ (reports, logs,
           frames, plants, scratch).
    DO NOT EDIT: everything else, in particular data/look/l1..l4.klook, shaders/, src/render/,
           src/app/, src/look/, src/include/, src/sim/, src/platform/, tools/, every existing test
           and fixture directory (tests/rooms/, tests/replays/, tests/look/, tests/pal/,
           tests/golden/, tests/aros/, tests/m2/, …), ~/Work/Kitty/Docs/, ~/Work/Kitty/llm-wiki/,
           README.md, LICENSE, every existing build/<round>/ directory.
    BUILDS: host g++ through the repo Makefile. The AROS cross-build only through the Makefile, with
           the toolchain from the environment (`. Docs/Development/aros-env.sh`); compile and link
           only, never run on a guest.
    RUN: the repo's binaries and tests; build/linux/kitty and build/linux-debug/kitty only with
           --headless and the lavapipe VK_DRIVER_FILES above; build/tools/kitty-look; the gates
           below exactly as specified; read-only shell commands; small analysis scripts you write
           under build/m3m/ (Python 3 standard library only, run with `python3 -I`); the
           Vulkan4AROS audit script (S-v4a) exactly as specified.
    VULKAN4AROS REPO, ~/Work/aros-up/, ~/Work/Opencode/, ~/.claude/: READ-ONLY.
    GIT: read-only (status, log, show, diff, rev-parse, ls-files, archive into build/m3m/). No
           commit, reset, checkout, restore, switch, branch, stash, tag, merge, rebase, push, or
           anything that moves HEAD, the index or a ref, for any reason. The owner commits after
           review.
    PACKAGES: install nothing. WEB: read-only research allowed; post nothing, download no binaries.

Don't ask for, infer, widen or grant any authorization yourself. If the work seems to need
something outside this block, stop that item, mark it FAIL or BLOCKED, and list it in the report.

## Time budget (read this first)

Harness2 stops the run at 3 hours. M3k and M3l, both this size, finished. So:

- In W0, write `build/m3m/report.md` as a skeleton with all seven section headings. Fill section 7
  (reading) right after W1 in at most 40 lines, then fill every other section the moment its
  material exists. **Keep the reading short: at most 45 minutes before the first edit.**
- Write each gate's census line into `build/m3m/census.txt` as soon as the gate finishes. When a
  gate is re-run, **replace** its line; never leave an old FAIL next to a new PASS.
- Compare HASH lines and replay hashes only, never make's `Entering directory` lines or paths.
- **Plants run only in a copy** (`build/m3m/plant/<name>/`, made with `git archive` or `cp -a`
  of the tree), never in the live tree. After the plants, run `git diff --stat` and
  `git status --porcelain` on the live tree and compare them with what you had before the
  plants; they must be identical (gate S-clean).
- Order: the render gates, then the bench gates, then the plants, then S-clean, then AROS and the
  audit, then the census line and the report.

## Required reading and tools (before any edit; list each in report section 7)

1. **Skills.** Read and follow every relevant skill in `~/.claude/skills/`, at least:
   `karpathy-guidelines/SKILL.md`, `karpathy-llm-wiki/SKILL.md` (how to query the wikis),
   `aros-development/SKILL.md` (the AROS cross-build gates and the AROS shell rules D182's script
   must follow) and `aros-audit/SKILL.md` (S-v4a). If your client loads skills itself, use it;
   otherwise read the files.
2. **The Kitty llm-wiki** (`llm-wiki/` in the repo, read-only): start at `wiki/index.md`; read
   `wiki/game-design/art-bible.md`, `wiki/engine/renderer.md`, the M3j, M3k and M3l sections and
   the "Real hardware: Dell E6320" section of `wiki/process/m3-implementation.md` (the engine on
   the Dell, 2026-12-18), and `wiki/process/opencode-dispatch-lessons.md`. In the raw art bible
   `raw/game-design/2026-10-31-art-bible-v2a.md`, read §2.1 (the L4 row), §2.3 (the budgets and
   the cut order) and §11 E3. In the raw engine design `raw/engine-design/2026-10-30-engine-design-rev5.md`,
   read §11 (performance budgets). Read `raw/reviews/2026-12-18-engine-on-the-dell-at-m3l.md`.
3. **The Vulkan4AROS llm-wiki** (`~/Work/projects/Vulkan4Aros/llm-wiki/`, read-only): start at
   `index.md`; consult it for the AROS build facts S-aros relies on and for the AROS shell rules
   D182's `.aros` script must follow (`aros-shell-commands.md`, `shell-redirection.md`: no `for`
   loop, `>` redirection on a command line, `Echo "rc=$RC"` after each run). Report what it
   records about timing llvmpipe on AROS (thread count, JIT, frame times), with file and line,
   or say it records nothing. Where it and this prompt disagree, stop and report.
4. **The code you build on**: `data/look/l4.klook` (the whole file, and the comments in
   `l1..l3.klook` for the style); `tools/look_parse.cpp` (the grammar: `LOOK`, `RES BASE`,
   `LIGHTS`, `FX` and their limits); `src/include/look.h` (`LookProfile`, `look_fog`,
   `look_point_lights`, `look_hash`); `Makefile` (`LOOK_BINS`, the `build/look/%.lookbin`
   rule); `src/benchmark/bench.cpp` and `bench_internal.h` (`bench_lite`, the BENCH line);
   `src/render/render_internal.h` (`RendCtx::look`, a `RenderLook`); `src/app/main.cpp`
   (`--bench`, `load_look_file`); `tests/t-look.cpp` (`k_prof`, `g_set`, `check_profile`).
5. **Internet research only where the wikis and sources fall short.** Cite each fact you rely on
   (file:line or URL).
6. **The Vulkan4AROS audit script** (gate S-v4a below).

## What this task is

- Three new shipped profiles, the art bible's cut steps 1–3 applied cumulatively to L4 (D179).
- The BENCH line names the look it measured (D180).
- t-look checks that each cut changes only its own fields, so nothing else about L4's look is cut
  ("never cut readability", art bible §2.3) (D181).
- A ladder script for the host and one for the Dell (D182).

Nothing else changes: no renderer, shader, scene, sim or engine-option change; L1–L4 render
exactly as now. The decision which step L4 ships with is the owner's, after the Dell run.

## Verified facts (measured 2026-12-18 — don't re-derive, don't contradict)

| Fact | Measured |
|---|---|
| Repo | `~/Work/Kitty`, `main` at `d022fb3` (tree `b2c93cca`), clean. Code identical to `256257a` (M3l); only `llm-wiki/` changed since. |
| Host gates at HEAD | `make test` rc 0 (`t-look checks=1034 fails=0`); `make test-ubsan` rc 0; `build/tools/kitty-lint src` rc 0; `tests/rooms/check.sh`: `CENSUS rooms pass=45 fails=0 blocked=0`; `make linux` and `make linux-debug` rc 0; 72 HASH lines in t-sim, t-snapshot, t-input, t-level, t-flowfield, t-session, t-hub, t-seq, t-look (four of them `HASH look.l1`..`look.l4`); `make replays` leaves `tests/replays/` unchanged. |
| Headless lavapipe frames | `VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.json build/linux/kitty --headless --frames 300 --dump 0,150,299 --out DIR [--look FILE]`, all rc 0, `validation_messages=0`. Files are `DIR/frame_000.bgra` etc., raw B8G8R8A8, `w*h*4` bytes. sha256 prefixes of `frame_000 frame_150 frame_299`: default and `l1`: `878c26097f01fc0c 43998564db836431 1934b465645ac710`; `l2`: `065f3cd24f9a2a2f 8608a5863ea0ab71 518750d00e29423f`; `l3`: `72fe0b5591da7515 9aa1315f47d42c19 ec06216575e53654`; `l4`: `45a3ed6eb43ad9b2 7707180b160f4151 035beb07d58bb88a` (`shaders=6 pipelines=9`, `look=4 internal=640x512 … lit=1 points=4 alpha=1 fog=1`). |
| The three cuts, measured with scratch profiles | Each is `data/look/l4.klook` with only these lines changed. **Cut 1:** `FX POOLS FOG BLOOM_ENH` → `FX POOLS`: frames `446acd7d0b5b5c02 02d4b86dbbf74b73 4088e34cfb2e59e1` (= M3k's L4), log `points=4 alpha=1 fog=0`. **Cut 2:** cut 1 plus `LIGHTS 1 4` → `LIGHTS 1 1`: `ad6c02ef27fc17c1 91d08dc0482afdc7 25b30cf2fe703c11`, `points=1 … fog=0`. **Cut 3:** cut 2 plus `RES BASE 640x512` → `RES BASE 480x384`: `109e40fa7eae19a4 c9097b726b4eb328 579d91260c71d445`, `internal=480x384`, frame files 737280 bytes. All `shaders=6 pipelines=9`, `validation_messages=0`. The `LOOK` line's name does not change the frames. |
| Bench | `build/linux/kitty --headless --bench --frames 300 --look FILE` prints one line `BENCH lp_threads=… overdraw=1 frames=300 init_ms=… pipeline_ms=… ms_min=… ms_med=… ms_p95=… ms_max=… cpu="…" virt=host driver="…"`. Host (Ryzen 7 9800X3D, Mesa 26.3.1, LLVM 23.1.5) `ms_med`: L4 6.466, cut 1 5.758, cut 2 4.686, cut 3 3.076. No script or test parses the BENCH line today. |
| The Dell | AROS, `RAM:vulkan.library` v1.0, `llvmpipe (LLVM 20.1.0, 256 bits)`. The engine there is run as `kitty --headless … --spv <dir> [--look <file>]` under `Stack 1048576`, stdout redirected with `>` on the command line; the AROS shell has no loops and no `2>&1`. |
| Look grammar | `LOOK <level> <name>` with the name 1..15 of `[A-Za-z0-9_]`; `LIGHTS <key 0..1> <points 0..4>`; `FX` takes any of `CYCLE POOLS FOG BLOOM_ENH` or `NONE`. `look_fog(p)` is true only for a lit profile with the FOG bit; `look_point_lights(p)` returns the profile's point count for a lit profile. |
| AROS build | `. Docs/Development/aros-env.sh`; `make aros` rc 0 at `und=0 r12=0`; `make aros-m2 aros-m3a aros-m4a aros-m3d aros-m3e aros-m3f` → six `PASS` lines. |
| Vulkan4AROS audit baseline | `bash ~/Work/projects/Vulkan4Aros/scripts/aros_audit.sh` at `8a97508b`: rc 0, "All checks passed". The sandbox denies `cd` into that directory; run it by full path. If it can't run, the gate is BLOCKED. |

## Design deltas (D179–D182 are new — implement exactly; list them in the report)

**D179 — the three cut profiles.** New `data/look/l4c1.klook`, `l4c2.klook`, `l4c3.klook`, each a
copy of `data/look/l4.klook` with a header comment saying which art bible §2.3 steps it applies
and that it exists to be measured, and only these lines changed:

| File | `LOOK` line | `LIGHTS` | `FX` | `RES BASE` |
|---|---|---|---|---|
| `l4c1.klook` | `LOOK 4 ModernCut1` | `1 4` | `POOLS` | `640x512` |
| `l4c2.klook` | `LOOK 4 ModernCut2` | `1 1` | `POOLS` | `640x512` |
| `l4c3.klook` | `LOOK 4 ModernCut3` | `1 1` | `POOLS` | `480x384` |

`BLOOM_ENH` goes with FOG in step 1 (§2.3 cuts "bloom and fog"). Every other line, `TRIS 17000`
included, stays exactly as in `l4.klook`. In the `Makefile`, add the three `build/look/l4cN.lookbin`
to `LOOK_BINS` (nothing else in the Makefile changes).

**D180 — the BENCH line names its look.** In `bench_lite`, append to the end of the BENCH line,
after `driver="…"`: ` internal=%ux%u lit=%u points=%u alpha=%u fog=%u`, from `r.look.w`,
`r.look.h`, `r.look.lit`, `r.look.points`, `r.look.alpha`, `r.look.fog`. Every existing field keeps
its name, order and format. Make the line buffer large enough; check `rt_fmt` truncation is not
hit (the line must end with `fog=<n>`).

**D181 — t-look checks.** Append after every existing check, loading the three new files the way
`k_prof` loads the shipped four (parse each, check rc), without adding them to `g_set` or touching
any existing check or HASH line:
- each parses and has level 4;
- each equals the parsed `l4` profile in **every** `LookProfile` field except `name`, `fx`,
  `light_points`, `base_w`, `base_h` (compare field by field, one check per profile, naming the
  first differing field in the failure message);
- `fx`: all three equal `LOOK_FX_POOLS`; `look_fog` is false for all three;
- `look_point_lights`: 4 for cut 1, 1 for cuts 2 and 3;
- `base_w`/`base_h`: 640x512 for cuts 1 and 2, 480x384 for cut 3;
- `name`: `ModernCut1`, `ModernCut2`, `ModernCut3`.
No new HASH line.

**D182 — the ladder scripts.**
- `tests/perf/l4_ladder.sh` (bash, host): for `l4`, `l4c1`, `l4c2`, `l4c3` in that order, runs
  `build/linux/kitty --headless --bench --frames 300 --look build/look/<n>.lookbin` (the caller
  exports `VK_DRIVER_FILES`; the script does not set it), and prints one line per profile:
  `LADDER <n> internal=… points=… fog=… ms_med=… ms_p95=…`, taken from the BENCH line, then
  `LADDER done n=4`. rc 0 when all four runs are rc 0 and each printed a BENCH line, else rc 1. It
  makes the four lookbins with `make` if missing.
- `tests/perf/l4_ladder.aros` (AROS shell, for the Dell): run from a directory that holds `kitty`,
  `spv/` (the six `.spv`) and `look/` (`l4.lookbin`, `l4c1..3.lookbin`), after `CD` into it. It
  starts with `Stack 1048576`, then for each of the four profiles one command line
  `kitty --headless --bench --frames 300 --spv spv --look look/<n>.lookbin >ladder_<n>.log`
  followed by `Echo "rc=$RC" >>ladder_<n>.log`. No loops, no `2>&1`, no absolute volume names. A
  comment at the top says how to deploy and run it.

## Work items

1. **W0** — script 0 (`build/m3m/s0.sh`): record HEAD and tree, check both equal the pins and that
   `git status --porcelain` is empty; build the baseline from `git archive d022fb3` into
   `build/m3m/base/` (suites, tools) for S-hash. Write the report skeleton.
2. **W1** — the reading (at most 45 minutes); fill report section 7.
3. **W2** — D179 and D180; then S-ab and S-cuts before anything else.
4. **W3** — D181, D182; S-bench, S-ladder.
5. **W4** — the plants (in copies), S-clean, the remaining gates, the census, the report.

## Known-bad plants (each in its own copy under `build/m3m/plant/<name>/`, never in the live tree)

(a) `l4c1.klook` keeps `FOG` in its FX line → S-cuts and the t-look checks FAIL; (b) `l4c3.klook`
also changes `SHADE` (a readability cut the art bible forbids) → the D181 field-by-field check
FAILs, naming `shade`; (c) the BENCH line loses its `fog=` field → S-bench FAILs; (d)
`tests/perf/l4_ladder.sh` runs `l4c2` twice instead of `l4c3` → name the gate that catches it, or
report it uncaught and why. S-canfail counts (a), (b) and (c) as required; report (d) as found.

## Acceptance gates (each output in `build/m3m/logs/<name>.out`)

| Gate | Command | PASS when |
|---|---|---|
| S0.pin | script 0 | HEAD `d022fb3`, tree `b2c93cca…` recorded; tree clean at start (stops the round on FAIL) |
| S-host | `make test` | rc 0, every suite rc 0 |
| S-ubsan | `make test-ubsan` | rc 0 |
| S-lint | `build/tools/kitty-lint src` (after `make tools`) | rc 0 |
| S-engine | `make shaders linux linux-debug` | rc 0, and `build/look/l4c1.lookbin`, `l4c2`, `l4c3` exist (120 bytes each) |
| S-hash | HASH lines of the nine suites above, and `make replays` | byte-identical to `build/m3m/base/`, and `git status --porcelain tests/replays` empty after `make replays` |
| S-rooms | `tests/rooms/check.sh` | `CENSUS rooms pass=45 fails=0 blocked=0`, `ROOMS PASS` |
| S-look | `build/tests/t-look`, run twice | rc 0, `fails=0`, more checks than 1034, the four `HASH look.*` lines unchanged, both runs byte-identical |
| S-ab | headless frames: default, `--look build/look/l1..l4.lookbin` | each matches the facts' prefixes exactly; `validation_messages=0` |
| S-cuts | headless frames: `--look build/look/l4c1..3.lookbin` | each matches the facts' cut prefixes exactly; the `look=` line reads `points=4 … fog=0`, `points=1 … fog=0`, `internal=480x384 … points=1 … fog=0`; `shaders=6 pipelines=9`; `validation_messages=0`; save `frame_150` of L4 and of each cut as PNG under `build/m3m/png/` |
| S-bench | `--bench --frames 300` with each of `l4`, `l4c1..3` | rc 0; one BENCH line each, all old fields present in the old order, ending `internal=640x512 lit=1 points=4 alpha=1 fog=1` (l4), `… points=4 alpha=1 fog=0` (c1), `… points=1 alpha=1 fog=0` (c2), `internal=480x384 lit=1 points=1 alpha=1 fog=0` (c3); `ms_med` of cut 3 below `ms_med` of L4. Report all four `ms_med` and `ms_p95` |
| S-ladder | `VK_DRIVER_FILES=… bash tests/perf/l4_ladder.sh` | rc 0; five lines, `LADDER l4`, `l4c1`, `l4c2`, `l4c3`, `LADDER done n=4`, with the fields above |
| S-aros-script | read `tests/perf/l4_ladder.aros` | four kitty lines with `>ladder_<n>.log`, four `Echo "rc=$RC"` lines, `Stack 1048576` first, no `2>&1`, no `for`, no `:` volume names; quote the file in the report |
| S-canfail | plants (a), (b), (c) | each FAILs its gate; (d) reported as found |
| S-clean | `git diff --stat` and `git status --porcelain` before and after the plants | identical, and no plant edit in the live tree |
| S-aros | `. Docs/Development/aros-env.sh && make aros aros-m2 aros-m3a aros-m4a aros-m3d aros-m3e aros-m3f` | `make aros` rc 0; six `PASS` lines; every `aros-gates:` line at `und=0 r12=0` |
| S-v4a | `bash ~/Work/projects/Vulkan4Aros/scripts/aros_audit.sh` (read-only; temp files only under /tmp) | runs to its summary line with 0 errors; if it can't run in the sandbox: BLOCKED with the reason, never PASS |

If lavapipe can't run in the sandbox, S-ab, S-cuts, S-bench, S-ladder and plant (c) are BLOCKED
with the error line; everything else still runs.

`build/m3m/census.txt` lists one line per gate (the latest run only) and ends
`CENSUS chain ok gates=<n> pass=<n> fails=<n> blocked=<n>`.

## Report (`build/m3m/report.md`)

1. The census, copied from `census.txt`.
2. FAIL and BLOCKED gate lines, copied, nothing appended.
3. D179–D182 as implemented, one line each with file paths; line counts changed per file; the
   three profiles' changed lines; the four BENCH lines and the five LADDER lines verbatim.
4. Each plant: what it changes, the gate it breaks, the FAIL line (or why it is uncaught).
5. Files changed, from `git status --porcelain`, and the full `git diff --stat`.
6. Departures from this prompt: each one, or "none".
7. Reading and research (at most 40 lines): each skill read, each wiki article read (both wikis,
   including what the Vulkan4AROS wiki says about timing llvmpipe on AROS), each design source,
   web page or file relied on, with the fact it gave.

## Stop conditions

Stop the round and report when: script 0 fails; any step would need something outside the
authorization block; S-hash or S-ab shows any change; or a test exposes a defect in existing
`src/`: keep the test, mark FAIL, report the line; don't fix it.
