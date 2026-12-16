# M3f dispatch prompt: E3 look profiles as data, v0

> Source: Docs/Development/dispatch/m3f_look_profiles_opencode_prompt.md (gitignored; this is the committed copy), dispatched in the Claude Code session
> Collected: 2026-12-16
> Published: 2026-12-16

On 2026-12-16 the owner asked to "dispatch the next most logical task to Opencode, same rules".
The M3 items left were Ch1 art, disk Boing! and the L4 test room (GDD v3 M3 row). The L4 room
needs art bible E3 first ("a look profile per chapter, loaded as data"), and no engine code knew a
look level except the seq `LOOK` cue. M3f was chosen: E3's data side only, the renderer untouched.

Launch: tools/h2/h2_dispatch_launch.sh with --out build/m3f-run, model
nvidia/stepfun-ai/step-5-preview, ref 07a669ee2a7bd40855a04eda7a878b6f01692427, harvest
build/m3f. Baselines measured before the dispatch at `07a669e` (code identical to `8a22b65`):
make test rc 0 with 17 suites, `t-seq checks=133 fails=0`, `t-hub checks=119 fails=0`; the
Vulkan4AROS audit at `84eee808`: `Audit complete: 0 error(s), 0 warning(s)`.

The prompt as dispatched:

# opencode prompt — Kitty: Core Awakening, **M3f** (host only: E3 look profiles as data, v0) (2026-12-16)

## Owner authorization (read first — opencode never edits this block)

    PHASE: M3f (host only). The owner asked on 2026-12-16 for "the next most logical task". The M3
           items left are Ch1 art, disk Boing!, and the L4 test room (GDD v3 M3 row). The L4 room
           needs art bible E3 first: "a look profile per chapter, loaded as data". Nothing in the
           engine knows a look level yet. M3f builds E3's data side only: the profile, its parser,
           the chapter and hub mapping, the tier resolution, and tests. The renderer is not touched.
           M3e (aaeff50) is the last feature commit; the t-hub/t-seq capture fix is 8a22b65.
    BOOTS GRANTED: 0
    LANE: none. Nothing in this round starts an AROS guest, writes to ~/Work/lanes/, or talks to a
           spike server.
    WRITE: ~/Work/Kitty/ — the repo at HEAD 07a669e (tree hash pinned in script 0), only these
           new files: src/include/look.h, src/look/look.cpp, tools/look_parse.h,
           tools/look_parse.cpp, tests/t-look.cpp, everything under tests/look/ (good and bad
           fixtures), and data/look/l1.klook, l2.klook, l3.klook, l4.klook; and the Makefile
           (additive only: the new objects, t-look in TESTS, test and test-ubsan, engine object
           rules for src/look/ in all four variants, and a new `aros-m3f` target modelled on
           `aros-m3e`; no existing rule changed).
           Every other file this round writes goes under build/m3f/ (reports, logs, scratch, plants).
    DO NOT EDIT: everything else, in particular src/render/, src/sim/, src/include/ (except the new
           look.h), src/seq/, src/hub/, src/level/, src/session/, src/snapshot/, src/input/,
           src/save/, src/platform/, src/app/, shaders/, every existing test and fixture directory
           (tests/rooms/, tests/rooms-bad/, tests/replays/, tests/hub/, tests/seq/, tests/golden/,
           tests/aros/, tests/m2/), every existing file in tools/, ~/Work/Kitty/Docs/,
           ~/Work/Kitty/llm-wiki/, README.md, LICENSE, every existing build/<round>/ directory.
    BUILDS: host g++ through the repo Makefile. The AROS cross-build only through the Makefile, with
           the toolchain from the environment (`. Docs/Development/aros-env.sh`); compile and link
           only, never run on a guest.
    RUN: the repo's binaries and tests; the gates below exactly as specified; read-only shell
           commands; the Vulkan4AROS audit script (S-v4a) exactly as specified.
    VULKAN4AROS REPO, ~/Work/aros-up/, ~/Work/Opencode/, ~/.claude/: READ-ONLY.
    GIT: read-only (status, log, show, diff, rev-parse, ls-files). No commit, reset, checkout,
           restore, switch, branch, stash, tag, merge, rebase, push, or anything that moves HEAD,
           the index or a ref, for any reason. The owner commits after review.
    PACKAGES: install nothing. WEB: read-only research allowed; post nothing, download no binaries.

Don't ask for, infer, widen or grant any authorization yourself. If the work seems to need
something outside this block, stop that item, mark it FAIL or BLOCKED, and list it in the report.

## Time budget (read this)

Harness2 stops the run at 3 hours. In W0 write `build/m3f/report.md` as a skeleton with all seven
section headings, and fill each section the moment its material exists. Write each gate's census
line into `build/m3f/census.txt` as soon as the gate finishes. Don't re-run a passing gate without
a reason. M4c ran out of time before its report: keep the report current as you go.

## Required reading and tools (before any edit; list each in report section 7)

1. **Skills.** Read and follow every relevant skill in `~/.claude/skills/`, at least:
   `karpathy-guidelines/SKILL.md` (small, surgical changes, verifiable criteria),
   `karpathy-llm-wiki/SKILL.md` (how to query the wikis), `aros-development/SKILL.md` (the AROS
   cross-build gates, "verify before you claim") and `aros-audit/SKILL.md` (S-v4a). If your client
   loads skills itself, use it; otherwise read the files.
2. **The Kitty llm-wiki** (`llm-wiki/` in the repo, read-only): start at `wiki/index.md`; read at
   least `wiki/game-design/art-bible.md` (look levels, E1, E3), `wiki/game-design/gdd-v3.md`,
   `wiki/engine/renderer.md`, `wiki/process/m3-implementation.md` (M3d, M3e, the engine build fix:
   why every new `src/` directory needs engine object rules) and
   `wiki/process/opencode-dispatch-lessons.md`. Read the raw sources
   `raw/game-design/2026-10-31-art-bible-v2a.md` §2 (the look-level table §2.1, the fixed rules
   §2.2, the triangle budgets §2.3) and its §11 E3 row, and `raw/game-design/2026-10-31-gdd-v3.md`
   §3.2 (look levels, device tiers) and §4.1 (performance budgets). Full-text search `wiki/` and
   `raw/` for `look level`, `look profile`, `E3`, `MSAA`, `pixel aspect`, `true colour`, `hub uses`.
3. **The Vulkan4AROS llm-wiki** (`~/Work/projects/Vulkan4Aros/llm-wiki/`, read-only): start at
   `index.md`; consult it for the AROS build facts the S-aros gate relies on (r12, ET_REL, und=0,
   `-ffixed-r12`), and for what lavapipe on AROS can do (true colour, MSAA sample counts), which
   tells you whether a profile value is plausible. Where it and this prompt disagree, stop and
   report.
4. **The code you build on**: `src/include/seq.h` (the `LOOK` cue: levels 1..4, 0 = unchanged),
   `src/include/render_types.h` (`enum Tier { TIER_LAVAPIPE, TIER_NVK }`; it includes
   `vulkan.h`, so `look.h` must not include it), `src/hub/hub.cpp`, `tools/hub_parse.cpp`,
   `tools/seq_parse.cpp` and `tests/t-seq.cpp` (the newest module, parsers and test in the house
   style: copy their shape, including the Guru capture that makes its own folder with
   `pl_make_dir`), and the `aros-m3e` block of the `Makefile`.
5. **Internet research only where the wikis and sources fall short** (for example, how engines
   pick an integer upscale factor for non-square pixels). Cite each fact you rely on (file:line
   or URL).
6. **The Vulkan4AROS audit script** (gate S-v4a below).

## What this task is

Art bible §2: each chapter has a look level L1–L4 (resolution, pixel aspect, colour mode, shading,
textures, transparency, shadows, AA, lights, effects); the device tier (lavapipe or NVK) only
changes resolution and AA, never the look. §11 E3 asks for "a look profile per chapter, loaded as
data". The hub "uses the level of the highest completed chapter". The look is render-only and
never changes the state hash.

M3f builds the data side: a `.klook` profile format and its host-side parser, the four shipped
profiles with the art bible §2.1 values (they are proposed values; the data files are where the
owner will change them), the chapter-to-look and hub-to-look mapping, the resolution of a profile
for a device tier and a window size, a profile hash, and tests. No renderer change, no shader, no
Vulkan call, no golden image change. `World`, `hash_state` and every existing hash stay exactly as
they are.

## Verified facts (measured 2026-12-16 — don't re-derive, don't contradict)

| Fact | Measured |
|---|---|
| Repo | `~/Work/Kitty`, `main` at `07a669e` (tree `06367453`), clean. Code identical to `8a22b65` (only `llm-wiki/` changed since). M3e is `aaeff50`; M3d `978ebd7`; M4c `dd43462`. |
| Host gates at HEAD | `make test` rc 0 (17 suites in `TESTS`); `make test-ubsan` rc 0; `build/tools/kitty-lint src` rc 0; `tests/rooms/check.sh`: `CENSUS rooms pass=45 fails=0 blocked=0`, `ROOMS PASS`; `make linux` and `make linux-debug` rc 0. |
| Suites | `t-sim checks=96`, 18 HASH lines; `t-snapshot checks=44`, 11; `t-input checks=60`, 5; `t-level checks=234`, 12; `t-flowfield checks=93`, 4; `t-session checks=44`, 10; `t-save checks=182`, 0; `t-hub checks=119`, 4; `t-seq checks=133`, 4. All `fails=0`. |
| Look today | Only `seq.h` knows a look level (`SEQ_CUE_LOOK`, 1..4). `src/render/` has no look profile; `Tier` is in `render_types.h`, which includes `vulkan.h`. |
| Engine builds | `ENGINE_SRC` finds every `src/*.cpp`; each `src/<dir>/` needs `build/{linux,linux-debug,aros,aros-debug}/obj/<dir>/%.o` rules, or `make linux` / `make aros` break (M4a's `src/session/` did exactly that, fixed in `4d2e792`). |
| AROS build | `. Docs/Development/aros-env.sh`; `make aros-m2 aros-m3a aros-m4a aros-m3d aros-m3e` → five `PASS` lines; each `aros-gates:` line at `und=0 r12=0`. `make aros` rc 0. |
| Vulkan4AROS audit baseline | `cd ~/Work/projects/Vulkan4Aros && bash scripts/aros_audit.sh` at `84eee808`: rc 0, `Audit complete: 0 error(s), 0 warning(s)` (the repo has 3 uncommitted files of the owner's; leave them alone). In M3d's run the sandbox denied that directory; M3e got through by calling the script by its full path. If it can't run, the gate is BLOCKED (the owner's reviewer runs it). |

## Design deltas (D145–D149 are new — implement exactly; list them in the report)

**D145 — the profile and its parser.** `src/include/look.h` declares `LookProfile` (plain
integers and enums, no pointers) and the enums below. `tools/look_parse.{h,cpp}` parses a `.klook`
text file into a `LookProfile`, in `hub_parse`'s style: one line-numbered Guru line on the first
error, then `false`. One item per line, `;` starts a comment, every keyword exactly once, in any
order after `LOOK`:

    LOOK <level> <name>             ; level 1..4; name 1..15 chars of [A-Za-z0-9_]; first line
    RES BASE <w>x<h>                ; the baseline (lavapipe) internal resolution, 1..1920 x 1..1080
    RES ENH <w>x<h>                 ; the enhanced (NVK) internal resolution, same range
    RES ENH WINDOW <w>x<h>          ;   or: the window size, capped at <w>x<h> (≤ 1920x1080)
    PIXEL <pw>:<ph>                 ; pixel aspect, each 1..4 (1:2 = each pixel twice as tall)
    UPSCALE NEAREST | LINEAR
    COLOUR PALETTE <n> | COLOUR TRUE    ; n 2..32 (the E1 palette uniform holds 32)
    SHADE FLAT | BEVEL | GOURAUD_DITHER | PIXEL_LIGHT
    TEX NONE | TEX NEAREST <count> | TEX LINEAR <size>  ; count 1..8 per room; size 16..256, a power of 2
    TRANSP DITHER | ALPHA
    SHADOW NONE | CONTACT | BAKED | BLOB_AO
    AA <base> <enh>                 ; each NONE or MSAA4
    LIGHTS <key> <points>           ; key 0..1, points 0..4 (real-time lights only)
    FX NONE | FX <flag>...          ; flags CYCLE, POOLS, FOG, BLOOM_ENH, each at most once
    TRIS <n>                        ; the triangle budget per frame, 1..65535

Refuse, each with its own Guru message: a missing or repeated keyword; `LOOK` not first; an
unknown keyword or value; any number out of its range; and these cross-field rules from art bible
§2: `AA` base other than `NONE` ("none on baseline"); `PIXEL_LIGHT`, `ALPHA`, `TEX LINEAR`,
`POOLS`, `FOG` or `BLOOM_ENH` without `COLOUR TRUE`; `GOURAUD_DITHER`, `DITHER` or `CYCLE` with
`COLOUR TRUE`; `LIGHTS` with key or points above 0 unless `SHADE PIXEL_LIGHT` ("baked into palette
indices on L1–L3"); `RES ENH WINDOW` with `UPSCALE NEAREST`.

**D146 — the look module (`src/look/look.cpp`).** No file I/O, integer only, fixed arrays, no
allocation, no globals with constructors, no libm: `kitty-lint src` must pass. `look.h` must not
include `render_types.h`, `vulkan.h` or any sim header; it defines its own
`enum LookTier : u8 { LOOK_BASE = 0, LOOK_ENH = 1 }` (mapping `TIER_LAVAPIPE`/`TIER_NVK` onto it is
the renderer's job in a later round).

- `struct LookSet { LookProfile p[4]; }` and `bool look_set_check(const LookSet&)`: true only when
  `p[i].level == i + 1` for every i.
- `u32 look_for_chapter(u32 chapter)`: chapters 1..4 → 1..4; chapter 5 → 4 (the Ch5 composite
  is output at L4); anything else → 0 (refused).
- `u32 look_for_hub(u32 highest_completed)`: 0 → 1 (before any chapter the hub is L1);
  1..5 → `look_for_chapter` of it; anything else → 0.
- `bool look_resolve(const LookProfile&, LookTier, u32 win_w, u32 win_h, LookTarget*)` fills
  `LookTarget { u32 w, h; u32 scale; u8 linear; u8 msaa; }`:
  - `w, h`: `RES BASE` on `LOOK_BASE`; `RES ENH` on `LOOK_ENH`, or for `RES ENH WINDOW` the
    window size, each side capped at the profile's cap;
  - `scale` (nearest only): the displayed size is `disp_w = w * pw / m`, `disp_h = h * ph / m`
    with `m = min(pw, ph)`; `scale` is the largest integer k with `k * disp_w ≤ win_w` and
    `k * disp_h ≤ win_h`, and at least 1. For `UPSCALE LINEAR`, `scale = 0` (the renderer fits
    it);
  - `linear` 1 for `UPSCALE LINEAR`; `msaa` 1 or 4 from the tier's `AA` field;
  - refuse (false, target zeroed) a window of 0 on either side.
- `u64 look_hash(const LookProfile&)`: FNV-1a 64 (the sim's constants) over the field values, not
  raw struct bytes, in the grammar's order (level, name bytes, base w, h, enh kind, w, h, pw, ph,
  upscale, colour kind, palette n, shade, tex kind, tex value, transp, shadow, aa base, aa enh,
  key, points, fx flags as a bit set, tris).

**D147 — the shipped profiles.** `data/look/l1.klook` … `l4.klook`, with the art bible §2.1
values (a comment at the top of each says they are the proposed values from art bible v2a §2.1
and §2.3 and that this file is where they change):

| | L1 Dawn | L2 Bevel | L3 Foundry | L4 Modern |
|---|---|---|---|---|
| RES BASE | 320x256 | 640x256 | 640x512 | 640x512 |
| RES ENH | 320x256 | 640x256 | 640x512 | WINDOW 1920x1080 |
| PIXEL | 1:1 | 1:2 | 1:1 | 1:1 |
| UPSCALE | NEAREST | NEAREST | NEAREST | LINEAR |
| COLOUR | PALETTE 4 | PALETTE 16 | PALETTE 24 | TRUE |
| SHADE | FLAT | BEVEL | GOURAUD_DITHER | PIXEL_LIGHT |
| TEX | NEAREST 4 | NEAREST 4 | NEAREST 8 | LINEAR 256 |
| TRANSP | DITHER | DITHER | DITHER | ALPHA |
| SHADOW | NONE | CONTACT | BAKED | BLOB_AO |
| AA | NONE NONE | NONE NONE | NONE NONE | NONE MSAA4 |
| LIGHTS | 0 0 | 0 0 | 0 0 | 1 4 |
| FX | NONE | NONE | CYCLE | POOLS FOG BLOOM_ENH |
| TRIS | 3000 | 3000 | 6280 | 17000 |

Check each value against the raw art bible yourself and report any cell this table gets wrong
(don't silently change it: report it as a departure).

**D148 — the fixtures and tests.** `tests/look/bad/` holds one fixture per D145 refusal (every
missing keyword is one fixture, every cross-field rule is one). `tests/t-look.cpp` checks, at
least:

- every bad fixture is refused with its own Guru line (file and line number);
- the four shipped profiles parse, form a `LookSet` that passes `look_set_check`, and every field
  equals the D147 table, written into the test as constants;
- `look_set_check` fails for a set with two L2s, and for one in the wrong order;
- `look_for_chapter` for 0..6 and `look_for_hub` for 0..6, as a table;
- `look_resolve`, a hand-worked table of at least these rows (work each out by hand in the report):
  L1 base 1280x1024 → 320x256 scale 4; L1 base 800x600 → scale 2; L1 base 300x200 → scale 1;
  L2 base 1280x1024 → 640x256 scale 2 (displayed 640x512); L2 base 1920x1080 → scale 2;
  L3 enh 1920x1080 → 640x512 scale 2; L4 base 1920x1080 → 640x512 scale 0 linear msaa 1;
  L4 enh 2560x1440 → 1920x1080 msaa 4; L4 enh 1280x720 → 1280x720 msaa 4; any window 0 → refused;
- two parses of each profile give the same `look_hash`, and `look_hash` changes when any one
  field changes (one check per field).

Four `HASH look.l1` … `HASH look.l4 <16 hex>` lines, in level order.

**D149 — builds.** Add `t-look` to `TESTS`, `test` and `test-ubsan`; engine object rules for
`src/look/` in all four variants (so `make linux` and `make aros` keep building); and an `aros-m3f`
target that cross-builds `build/aros-m3f/t-look` modelled on `aros-m3e` (the `$(aros-gate)`
check, `und=0 r12=0`) and prints `AROS-M3F PASS`. `t-look` reads the profiles by the relative
paths `data/look/` and `tests/look/` (the CWD is the repo root, as for every suite). Don't add
anything to `tests/aros/`: a guest run is a later round with its own grant.

## Work items

1. **W0** — script 0 (`build/m3f/s0.sh`): record HEAD and tree, check both equal the pins, and that
   `git status --porcelain` is empty; make `build/m3f/base/` from `git archive 07a669e` and build
   its suites and tools there for the S-hash baselines. Write the report skeleton.
2. **W1** — the reading in "Required reading and tools", with notes for report section 7.
3. **W2** — D145 (the parser and the bad fixtures) and D147 (the four profiles).
4. **W3** — D146 (the module), then D148 (tests).
5. **W4** — D149, the plants, the gates, the census, the report.

## Known-bad plants (under `build/m3f/plant/`, applied to a copy, never left in the tree)

Each must make `t-look` FAIL: (a) `look_for_hub(0)` returns 0; (b) `look_resolve` ignores the
pixel aspect; (c) the parser accepts `AA MSAA4 …` on the baseline; (d) the parser accepts
`SHADE PIXEL_LIGHT` with `COLOUR PALETTE`; (e) `look_hash` leaves out the palette size.

## Acceptance gates (each output in `build/m3f/logs/<name>.out`)

| Gate | Command | PASS when |
|---|---|---|
| S0.pin | script 0 | HEAD `07a669e`, tree `06367453…` recorded; tree clean at start (stops the round on FAIL) |
| S-host | `make test` | rc 0, every suite rc 0, `t-look` among them |
| S-ubsan | `make test-ubsan` | rc 0, `t-look` among them |
| S-lint | `build/tools/kitty-lint src` (after `make tools`) | rc 0 |
| S-engine | `make linux` and `make linux-debug` | both rc 0, and `build/linux/kitty` contains `look_` symbols (`nm -C`) |
| S-iso | `grep -n '#include' src/include/look.h src/look/look.cpp` | no `render_types.h`, `vulkan`, `sim_types.h` or other sim header |
| S-hash | HASH lines of `t-sim`, `t-snapshot`, `t-input`, `t-level`, `t-flowfield`, `t-session`, `t-hub`, `t-seq`, and `make replays` output | byte-identical to `build/m3f/base/`; any change is a FAIL |
| S-rooms | `tests/rooms/check.sh` | `CENSUS rooms pass=45 fails=0 blocked=0` and `ROOMS PASS`, unchanged from the baseline |
| S-look | `build/tests/t-look`, run twice | rc 0, `fails=0`, the four `HASH look.*` lines, both runs byte-identical |
| S-golden | the D147 table and the D148 resolve table | their constants appear in `t-look.cpp` and pass; the report shows the resolve table worked out by hand |
| S-canfail | each plant | every plant FAILs `t-look`; the count equals the number of plants (5) |
| S-aros | `. Docs/Development/aros-env.sh && make aros aros-m2 aros-m3a aros-m4a aros-m3d aros-m3e aros-m3f` | `make aros` rc 0; six `PASS` lines (`AROS-M2` … `AROS-M3F`); every `aros-gates:` line at `und=0 r12=0` |
| S-v4a | `bash ~/Work/projects/Vulkan4Aros/scripts/aros_audit.sh` run from that directory (read-only; temp files only under /tmp) | runs to its summary line and matches the baseline above, or its ERROR lines are only environment errors that also appear at `84eee808` on a re-run (say which); if it can't run in the sandbox: BLOCKED with the reason, never PASS |

`build/m3f/census.txt` lists every gate line verbatim and ends
`CENSUS chain ok gates=<n> pass=<n> fails=<n> blocked=<n>`.

## Report (`build/m3f/report.md`)

1. The census, copied from `census.txt`.
2. FAIL and BLOCKED gate lines, copied, nothing appended.
3. D145–D149 as implemented, one line each with file paths; line counts per new file; any D147
   cell you found differing from the raw art bible.
4. Each plant: what it changes, the case it breaks, the FAIL line.
5. Files changed, from `git status --porcelain`, and the full `git diff --stat`.
6. Departures from this prompt: each one, or "none".
7. Reading and research: each skill read, each wiki article read (both wikis), each design source,
   web page or file relied on, with the fact it gave.

## Stop conditions

Stop the round and report when: script 0 fails; any step would need something outside the
authorization block; S-hash shows any change; or a test exposes a defect in existing `src/`:
keep the test, mark FAIL, report the line; don't fix it.
