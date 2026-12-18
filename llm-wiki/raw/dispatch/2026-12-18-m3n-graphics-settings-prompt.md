# M3n dispatch prompt: graphics settings, the settings/ module (engine design §4.15)

> Source: Docs/Development/dispatch/m3n_graphics_settings_opencode_prompt.md (gitignored; this is the committed copy), dispatched in the Claude Code session
> Collected: 2026-12-18
> Published: 2026-12-18

On 2026-12-18 the owner decided "We shouldn't optimize for the Dell" and that "the game UI should
also allow the user to change settings, from a menu", then said "Record and dispatch". M3n is the
engine side of that decision: `settings_default`, `settings_parse` and `settings_load` in a new
`src/settings/` module reading `Kitty/Fog`, `Kitty/PointLights` and `Kitty/Resolution` (D183);
`look_apply_settings`, which only lowers a profile (fog off clears FOG and BLOOM_ENH, points capped,
reduced resolution 3/4 only for window-resolution profiles) (D184); the engine applies them to
`--look` and logs `settings fog=… points=… res=…` (D185); a host test `tests/t-settings.cpp`
(D186). The menu, the font and `settings_set` are M3o.

Launch: tools/h2/h2_dispatch_launch.sh with --out build/m3n-run, model
nvidia/stepfun-ai/step-5-preview, ref 985944f349412fbf7ff43455708d889b53c2fbf4, harvest
build/m3n. Baselines at `985944f` (code identical to `97be537`): t-look checks=1058 fails=0, 72
HASH lines, the frame prefixes of default, L1-L4 and the three cuts as measured for M3m. The
Vulkan4AROS audit at `95f0403e` on 2026-12-18: rc 1, "Audit complete: 1 error(s), 0 warning(s)",
the one error its own Phase 4b3n "texel-view-compatible storage dims FAILED".

## The prompt as dispatched

# opencode prompt — Kitty: Core Awakening, **M3n** (host only: graphics settings, the `settings/` module, engine design §4.15) (2026-12-18)

## Owner authorization (read first — opencode never edits this block)

    PHASE: M3n (host only). On 2026-12-18 the L4 cut ladder ran on the owner's Dell E6320
           (ms_med L4 46.790, cut 1 41.684, cut 2 29.229, cut 3 18.740). The owner decided:
           "We shouldn't optimize for the Dell. Can we add settings in the UI to optimize
           performance?" and "the game UI should also allow the user to change settings, from a
           menu". So L4 ships at its full profile and the player lowers it with graphics
           settings. M3n builds the engine side: the `settings/` module's `settings_load`
           (engine design §4.15: settings are ENV:/ENVARC: variables) and three graphics
           settings — fog, point lights, resolution — applied to the loaded look profile, never
           raising it. The in-game settings menu (font, UI text, `settings_set`) is the next
           round, M3o, and is NOT in M3n. With no setting set, every existing frame and hash
           stays byte-identical.
    BOOTS GRANTED: 0
    LANE: none. Nothing in this round starts an AROS guest, writes to ~/Work/lanes/, or talks to a
           spike server.
    GPU: host lavapipe only, always selected with
           VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.json on every command that creates a
           Vulkan instance. Never run anything on the NVIDIA or the AMD (RADV) driver; never
           unset or widen VK_DRIVER_FILES. If lavapipe can't run in the sandbox, the render and
           bench gates are BLOCKED (never PASS) and the rest of the round goes on.
    WRITE: ~/Work/Kitty/ — the repo at HEAD 985944f (tree hash pinned in script 0), only:
           src/include/settings.h, src/settings/settings.cpp, src/settings/settings_env.cpp
           (new, D183); src/include/look.h and src/look/look.cpp (D184: look_apply_settings,
           additive only); src/app/main.cpp (D185: load and apply, one log line); src/include/
           modules.h (D183: the settings_load declaration, additive only); tests/t-settings.cpp
           (new, D186); Makefile (additive only: object rules for src/settings/ in the linux,
           linux-debug and aros builds, the t-settings target, and t-settings in TESTS, `test`
           and `test-ubsan`). Every other file this round writes goes under build/m3n/
           (reports, logs, frames, plants, scratch).
    DO NOT EDIT: everything else, in particular data/, shaders/, src/render/, src/platform/,
           src/sim/, src/benchmark/, tools/, every existing test and fixture directory
           (tests/t-look.cpp, tests/rooms/, tests/replays/, tests/look/, tests/pal/, tests/perf/,
           tests/golden/, tests/aros/, tests/m2/, …), ~/Work/Kitty/Docs/, ~/Work/Kitty/llm-wiki/,
           README.md, LICENSE, every existing build/<round>/ directory.
    BUILDS: host g++ through the repo Makefile. The AROS cross-build only through the Makefile, with
           the toolchain from the environment (`. Docs/Development/aros-env.sh`); compile and link
           only, never run on a guest.
    RUN: the repo's binaries and tests; build/linux/kitty and build/linux-debug/kitty only with
           --headless and the lavapipe VK_DRIVER_FILES above; the gates below exactly as
           specified; read-only shell commands; small analysis scripts you write under build/m3n/
           (Python 3 standard library only, run with `python3 -I`); the Vulkan4AROS audit script
           (S-v4a) exactly as specified.
    VULKAN4AROS REPO, ~/Work/aros-up/, ~/Work/Opencode/, ~/.claude/: READ-ONLY.
    GIT: read-only (status, log, show, diff, rev-parse, ls-files, archive into build/m3n/). No
           commit, reset, checkout, restore, switch, branch, stash, tag, merge, rebase, push, or
           anything that moves HEAD, the index or a ref, for any reason. The owner commits after
           review.
    PACKAGES: install nothing. WEB: read-only research allowed; post nothing, download no binaries.

Don't ask for, infer, widen or grant any authorization yourself. If the work seems to need
something outside this block, stop that item, mark it FAIL or BLOCKED, and list it in the report.

## Time budget (read this first)

Harness2 stops the run at 3 hours. M3k and M3l, both this size, finished; M3m's run died on a
connection error with nothing written down. So:

- In W0, write `build/m3n/report.md` as a skeleton with all seven section headings. Fill section 7
  (reading) right after W1 in at most 40 lines, then fill every other section the moment its
  material exists. **Keep the reading short: at most 45 minutes before the first edit.**
- Write each gate's census line into `build/m3n/census.txt` as soon as the gate finishes. When a
  gate is re-run, **replace** its line; never leave an old FAIL next to a new PASS.
- Compare HASH lines and replay hashes only, never make's `Entering directory` lines or paths.
- **Plants run only in a copy** (`build/m3n/plant/<name>/`, made with `git archive` or `cp -a`
  of the tree), never in the live tree. After the plants, run `git diff --stat` and
  `git status --porcelain` on the live tree and compare them with what you had before the
  plants; they must be identical (gate S-clean).
- **Every engine run sets its settings explicitly**: start each command with
  `env -u KITTY_FOG -u KITTY_POINTLIGHTS -u KITTY_RESOLUTION` and then add only the variables the
  gate names, so nothing inherited from the shell leaks in.
- Order: the host gates, then the render gates, then the plants, then S-clean, then AROS and the
  audit, then the census line and the report.

## Required reading and tools (before any edit; list each in report section 7)

1. **Skills.** Read and follow every relevant skill in `~/.claude/skills/`, at least:
   `karpathy-guidelines/SKILL.md`, `karpathy-llm-wiki/SKILL.md` (how to query the wikis),
   `aros-development/SKILL.md` (the AROS cross-build gates, and how `GetVar`/ENV: behave on AROS)
   and `aros-audit/SKILL.md` (S-v4a). If your client loads skills itself, use it; otherwise read
   the files.
2. **The Kitty llm-wiki** (`llm-wiki/` in the repo, read-only): start at `wiki/index.md`; read
   `wiki/engine/saves-and-settings.md` (the settings section and the 2026-12-18 owner decision),
   `wiki/game-design/art-bible.md`, the M3j–M3m sections of `wiki/process/m3-implementation.md`,
   and `wiki/process/opencode-dispatch-lessons.md`. Read the raw decision
   `raw/project/2026-12-18-settings-menu-decision.md`; in the raw engine design
   `raw/engine-design/2026-10-30-engine-design-rev5.md`, read §3.2 (the `settings/` interface)
   and §4.15; in the raw art bible `raw/game-design/2026-10-31-art-bible-v2a.md`, read §2.1 and
   §2.3.
3. **The Vulkan4AROS llm-wiki** (`~/Work/projects/Vulkan4Aros/llm-wiki/`, read-only): start at
   `index.md`; consult it for the AROS build facts S-aros relies on and for what it records about
   `GetVar`, `ENV:` and `ENVARC:` on AROS (process-local vs global variables, the
   `GVF_GLOBAL_ONLY` flag, newline handling). Report that with file and line, or say it records
   nothing. Where it and this prompt disagree, stop and report.
4. **The code you build on**: `src/include/platform.h` and both `pl_env_get` implementations
   (`src/platform/linux/plat.cpp`: `Kitty/PointLights` is read as the environment variable
   `KITTY_POINTLIGHTS`; `src/platform/aros/plat.cpp`: `GetVar(key, v, n, 0)`);
   `src/render/render_init.cpp` (the one existing ENV read, `Kitty/Renderer`); `src/include/
   look.h` and `src/look/look.cpp` (`LookProfile`, `look_is_lit`, `look_point_lights`,
   `look_fog`, `look_check`, `look_resolve`); `src/app/main.cpp` (`load_look_file`,
   `run_engine`, the `look=` log line); `tools/look_parse.h` (`look_parse_file`, for the test);
   `tests/t-look.cpp` (the style of a host test and its `check`); the Makefile's per-directory
   object rules (`build/linux/obj/look/%.o`, `build/linux-debug/obj/look/%.o`,
   `build/aros/obj/look/%.o`), the t-look target and `test-ubsan`; `tools/kitty-lint.rules`.
5. **Internet research only where the wikis and sources fall short.** Cite each fact you rely on
   (file:line or URL).
6. **The Vulkan4AROS audit script** (gate S-v4a below).

## What this task is

- A `settings/` module that reads three graphics settings (D183).
- A look rule that applies them to a profile, only ever lowering it (D184).
- The engine loads the settings and applies them to `--look` (D185).
- A host test, t-settings (D186).

Nothing else changes: no renderer, shader, scene, sim or platform change, no menu, no
`settings_set`. With no setting set, every run renders exactly as now.

## Verified facts (measured 2026-12-18 — don't re-derive, don't contradict)

| Fact | Measured |
|---|---|
| Repo | `~/Work/Kitty`, `main` at `985944f` (tree `b22f181b`), clean. Code identical to `97be537` (M3m); only `llm-wiki/` changed since. |
| Host gates at HEAD | `make test` rc 0 (`t-look checks=1058 fails=0`); `make test-ubsan` rc 0; `build/tools/kitty-lint src` rc 0; `tests/rooms/check.sh`: `CENSUS rooms pass=45 fails=0 blocked=0`; `make linux` and `make linux-debug` rc 0; 72 HASH lines in t-sim, t-snapshot, t-input, t-level, t-flowfield, t-session, t-hub, t-seq, t-look; `make replays` leaves `tests/replays/` unchanged. |
| Headless lavapipe frames | `VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.json build/linux/kitty --headless --frames 300 --dump 0,150,299 --out DIR [--look FILE]`, all rc 0, `validation_messages=0`. Files `DIR/frame_000.bgra` etc., raw B8G8R8A8. sha256 prefixes of `frame_000 frame_150 frame_299`: default and `l1`: `878c26097f01fc0c 43998564db836431 1934b465645ac710`; `l2`: `065f3cd24f9a2a2f 8608a5863ea0ab71 518750d00e29423f`; `l3`: `72fe0b5591da7515 9aa1315f47d42c19 ec06216575e53654`; `l4`: `45a3ed6eb43ad9b2 7707180b160f4151 035beb07d58bb88a` (`look=4 internal=640x512 … lit=1 points=4 alpha=1 fog=1`). |
| The cut profiles (`build/look/l4c1..3.lookbin`, M3m) | cut 1 (FX POOLS): `446acd7d0b5b5c02 02d4b86dbbf74b73 4088e34cfb2e59e1`, `points=4 … fog=0`; cut 2 (also LIGHTS 1 1): `ad6c02ef27fc17c1 91d08dc0482afdc7 25b30cf2fe703c11`, `points=1 … fog=0`; cut 3 (also RES BASE 480x384): `109e40fa7eae19a4 c9097b726b4eb328 579d91260c71d445`, `internal=480x384`, 737280-byte frames. The profile name does not change frames. |
| L4 profile | `res_kind` `LOOK_RES_WINDOW`, base 640x512, `light_points` 4, `fx` `LOOK_FX_POOLS \| LOOK_FX_FOG \| LOOK_FX_BLOOM_ENH`. L1–L3: `res_kind` `LOOK_RES_FIXED`, `light_points` 0, no FOG or BLOOM_ENH bit (L3 has `LOOK_FX_CYCLE`). |
| Bench | `--bench --frames 300 --look FILE` prints one `BENCH …` line ending `internal=%ux%u lit=%u points=%u alpha=%u fog=%u` (M3m D180). |
| AROS build | `. Docs/Development/aros-env.sh`; `make aros` rc 0 at `und=0 r12=0`; `make aros-m2 aros-m3a aros-m4a aros-m3d aros-m3e aros-m3f` → six `PASS` lines. |
| Vulkan4AROS audit | `bash ~/Work/projects/Vulkan4Aros/scripts/aros_audit.sh`, Vulkan4AROS at `95f0403e`: see the S-v4a row for the baseline. The sandbox denies `cd` into that directory; run it by full path. If it can't run, the gate is BLOCKED. |

## Design deltas (D183–D186 are new — implement exactly; list them in the report)

**D183 — the `settings/` module.** New `src/include/settings.h`:

```cpp
enum SetRes : u8 { SET_RES_FULL = 0, SET_RES_REDUCED = 1 };
struct Settings { u8 fog; u8 points; u8 res; };   // fog 0/1, points 0..4, res SetRes
Settings settings_default();                       // fog 1, points 4, res SET_RES_FULL
// key is "Kitty/Fog", "Kitty/PointLights" or "Kitty/Resolution". Returns true and sets that one
// field when value is valid for key; returns false and leaves *s unchanged otherwise.
bool settings_parse(Settings* s, const char* key, const char* value);
```

- Values are matched case-insensitively after trimming leading and trailing spaces, tabs, CR and
  LF. `Kitty/Fog`: `ON` or `1` → 1, `OFF` or `0` → 0. `Kitty/PointLights`: one digit `0`..`4`.
  `Kitty/Resolution`: `FULL` or `REDUCED`. Anything else (empty, `2` for fog, `5`, `-1`, `04`,
  `FULLL`, an unknown key, a null pointer) → false.
- `settings_default` and `settings_parse` live in `src/settings/settings.cpp`, which includes no
  platform, render or sim header, so the host test links it alone.
- `void settings_load(Settings& s, Plat& p)` lives in `src/settings/settings_env.cpp` and is
  declared in `modules.h` next to the other §3.2 interfaces (the design's `struct Settings;`
  forward declaration becomes the full struct from `settings.h`). It sets `s =
  settings_default()`, then for each of the three keys reads `pl_env_get`; an empty value keeps
  the default silently; a value `settings_parse` refuses keeps the default and logs one line
  `settings_bad key=<key> value=<value>` (engine design §4.15 E: "Missing key → default value +
  log once").
- `settings_set` is M3o's and is not written.

**D184 — `look_apply_settings`.** In `look.h`/`look.cpp`, additive:

```cpp
// Lowers p by the player's graphics settings (owner decision 2026-12-18); never raises a field.
void look_apply_settings(LookProfile* p, const Settings& s);
```

- `s.fog == 0`: clear `LOOK_FX_FOG` and `LOOK_FX_BLOOM_ENH` from `p->fx` (art bible §2.3 cuts
  "bloom and fog" together); every other bit stays.
- `p->light_points = min(p->light_points, s.points)`.
- `s.res == SET_RES_REDUCED` and `p->res_kind == LOOK_RES_WINDOW`: `base_w = base_w * 3 / 4`,
  `base_h = base_h * 3 / 4` (640x512 → 480x384). Fixed-resolution profiles (L1–L3) keep their
  size: their pixel grid is their style.
- No other field changes, `name` included. `look.h` includes `settings.h` (or forward-declares
  `Settings`); `look.cpp` still includes no platform, render or sim header.
- So `look_apply_settings(l4, {fog 0, points 4, FULL})` equals the l4c1 profile in every field
  but `name`; `{0, 1, FULL}` equals l4c2; `{0, 1, REDUCED}` equals l4c3; and default settings
  leave every shipped profile unchanged.

**D185 — the engine.** In `run_engine`, before `load_look_file`: `Settings set;
settings_load(set, plat);` and log `settings fog=%u points=%u res=%s` (`full` or `reduced`) once.
`load_look_file` takes the settings and calls `look_apply_settings(&p, set)` right after
`look_decode` and before `look_resolve`, so `internal=`, `points=`, `fog=` in the `look=` log line
and in the BENCH line show the lowered look. Without `--look` nothing is applied (an unprofiled
run has no profile to lower) and frames don't move. No new command-line option.

**D186 — `tests/t-settings.cpp`.** A host test in the style of t-look (its own `check`, a final
`t-settings checks=<n> fails=<n>` line and `PASS t-settings` / `FAIL t-settings`, rc 1 on any
failure), linked with `settings.o`, `look.o` and `look_parse.o` (no platform object). In `TESTS`,
`test` and `test-ubsan`. No HASH line. It checks:
- `settings_default()` is fog 1, points 4, res full;
- a parse table: every accepted spelling above, including lower case and surrounding whitespace
  (`" off\n"`, `"Reduced"`), sets the right field; every refused value above returns false and
  leaves the struct byte-identical;
- with `data/look/l4.klook` and `l4c1..3.klook` parsed: the three lowerings above equal the cut
  profiles in every field but `name` (compare field by field, naming the first differing field on
  failure);
- default settings leave `l1..l4` unchanged; the lowest settings `{0, 0, REDUCED}` leave `l1..l3`
  unchanged and give l4 `light_points` 0 and base 480x384;
- nothing is raised: a copy of l4c2 (1 point) with points 4 keeps 1 point; l4c1 (no FOG) with fog
  1 stays without FOG; l4c3 (480x384) with res full stays 480x384.

## Work items

1. **W0** — script 0 (`build/m3n/s0.sh`): record HEAD and tree, check both equal the pins and that
   `git status --porcelain` is empty; build the baseline from `git archive 985944f` into
   `build/m3n/base/` (suites, tools) for S-hash. Write the report skeleton.
2. **W1** — the reading (at most 45 minutes); fill report section 7.
3. **W2** — D183, D184, D186; S-host, S-settings.
4. **W3** — D185; S-ab, S-set, S-bench.
5. **W4** — the plants (in copies), S-clean, the remaining gates, the census, the report.

## Known-bad plants (each in its own copy under `build/m3n/plant/<name>/`, never in the live tree)

(a) `look_apply_settings` sets `light_points = s.points` (raises it) → t-settings FAILs; (b) fog
off clears FOG but not BLOOM_ENH → t-settings FAILs (the l4c1 comparison names `fx`); (c) reduced
resolution also applies to fixed profiles → t-settings and S-set (L3) FAIL; (d) `settings_load`
never calls `pl_env_get` (always defaults) → name the gate that catches it, or report it
uncaught and why. S-canfail counts (a), (b) and (c) as required; report (d) as found.

## Acceptance gates (each output in `build/m3n/logs/<name>.out`)

| Gate | Command | PASS when |
|---|---|---|
| S0.pin | script 0 | HEAD `985944f`, tree `b22f181b…` recorded; tree clean at start (stops the round on FAIL) |
| S-host | `make test` | rc 0, every suite rc 0, t-settings among them |
| S-ubsan | `make test-ubsan` | rc 0, t-settings among them |
| S-lint | `build/tools/kitty-lint src` (after `make tools`) | rc 0 |
| S-engine | `make shaders linux linux-debug` and the seven lookbins (`l1..l4`, `l4c1..3`) | rc 0 |
| S-hash | HASH lines of the nine suites above, and `make replays` | byte-identical to `build/m3n/base/`, and `git status --porcelain tests/replays` empty after `make replays` |
| S-rooms | `tests/rooms/check.sh` | `CENSUS rooms pass=45 fails=0 blocked=0`, `ROOMS PASS` |
| S-look | `build/tests/t-look` | rc 0, `t-look checks=1058 fails=0`, its four `HASH look.*` lines unchanged |
| S-settings | `build/tests/t-settings`, run twice | rc 0, `fails=0`, both runs byte-identical |
| S-ab | headless frames, no KITTY_* variable: default and `--look build/look/l1..l4.lookbin` | each matches the facts' prefixes exactly; log `settings fog=1 points=4 res=full`; `validation_messages=0` |
| S-set | headless frames with `--look build/look/l4.lookbin` and (i) `KITTY_FOG=OFF`, (ii) also `KITTY_POINTLIGHTS=1`, (iii) also `KITTY_RESOLUTION=REDUCED` | (i) = cut 1, (ii) = cut 2, (iii) = cut 3 prefixes exactly, with the matching `look=` line; (iv) `KITTY_FOG=off` (lower case) = cut 1; (v) all three variables with `l1`, `l2`, `l3` and with no `--look`: each = its S-ab prefixes; (vi) `KITTY_POINTLIGHTS=9` with `l4` = the l4 prefixes, rc 0, and the log holds `settings_bad key=Kitty/PointLights value=9`; `validation_messages=0` everywhere; save `frame_150` of (iii) as PNG under `build/m3n/png/` |
| S-bench | `--bench --frames 300 --look build/look/l4.lookbin`, with no KITTY_* variable and with all three set as in S-set (iii) | rc 0; the BENCH lines end `internal=640x512 lit=1 points=4 alpha=1 fog=1` and `internal=480x384 lit=1 points=1 alpha=1 fog=0`; the second `ms_med` below the first. Report both `ms_med` |
| S-canfail | plants (a), (b), (c) | each FAILs its gate; (d) reported as found |
| S-clean | `git diff --stat` and `git status --porcelain` before and after the plants | identical, and no plant edit in the live tree |
| S-aros | `. Docs/Development/aros-env.sh && make aros aros-m2 aros-m3a aros-m4a aros-m3d aros-m3e aros-m3f` | `make aros` rc 0 with `settings.o` and `settings_env.o` in the AROS engine; six `PASS` lines; every `aros-gates:` line at `und=0 r12=0` |
| S-v4a | `bash ~/Work/projects/Vulkan4Aros/scripts/aros_audit.sh` (read-only; temp files only under /tmp) | runs to its summary line with the same errors as the baseline Claude measured before this dispatch (BASELINE_V4A below); a new error is FAIL; if it can't run: BLOCKED with the reason, never PASS |

BASELINE_V4A (measured by Claude on 2026-12-18, Vulkan4AROS at `95f0403e`): rc 1, `Audit complete:
1 error(s), 0 warning(s)`; the one error is Vulkan4AROS's own Phase 4b3n, "texel-view-compatible
storage dims FAILED" (`[FAIL] dispatch not recorded`), present before this round and unrelated to
Kitty. S-v4a PASSes when that is still the only error.

If lavapipe can't run in the sandbox, S-ab, S-set, S-bench and the render part of plant (c) are
BLOCKED with the error line; everything else still runs.

`build/m3n/census.txt` lists one line per gate (the latest run only) and ends
`CENSUS chain ok gates=<n> pass=<n> fails=<n> blocked=<n>`.

## Report (`build/m3n/report.md`)

1. The census, copied from `census.txt`.
2. FAIL and BLOCKED gate lines, copied, nothing appended.
3. D183–D186 as implemented, one line each with file paths; line counts changed per file; the
   `settings` and `look=` log lines of each S-set run and the two BENCH lines verbatim.
4. Each plant: what it changes, the gate it breaks, the FAIL line (or why it is uncaught).
5. Files changed, from `git status --porcelain`, and the full `git diff --stat`.
6. Departures from this prompt: each one, or "none".
7. Reading and research (at most 40 lines): each skill read, each wiki article read (both wikis,
   including what the Vulkan4AROS wiki says about `GetVar`/ENV:/ENVARC: on AROS), each design
   source, web page or file relied on, with the fact it gave.

## Stop conditions

Stop the round and report when: script 0 fails; any step would need something outside the
authorization block; S-hash or S-ab shows any change; or a test exposes a defect in existing
`src/`: keep the test, mark FAIL, report the line; don't fix it.
