# M3e dispatch prompt: the in-engine cutscene player v0

> Source: Docs/Development/dispatch/m3e_seq_player_opencode_prompt.md (gitignored; this is the committed copy), dispatched in the Claude Code session
> Collected: 2026-12-15
> Published: 2026-12-15

On 2026-12-15 the owner asked to "dispatch the next most logical task to Opencode, same rules".
The in-engine cutscene player was chosen: the M3 item still unbuilt that needs no art and no
guest (GDD v3 §4.2 and the M3 row; art bible E2, "in-engine cutscenes by M3").

Launch: tools/h2/h2_dispatch_launch.sh with --out build/m3e-run, model
nvidia/stepfun-ai/step-5-preview, ref 5402a913ffd58ed61efb9cfe16311f46a7f8231d, harvest
build/m3e. Baselines measured before the dispatch at `5402a91`: make test rc 0, make linux rc 0,
`t-hub checks=119 fails=0`, `CENSUS rooms pass=45 fails=0 blocked=0`; the Vulkan4AROS audit at
`4ea8b682`: `Audit complete: 0 error(s), 0 warning(s)`.

The prompt as dispatched:

# opencode prompt — Kitty: Core Awakening, **M3e** (host only: the in-engine cutscene player v0) (2026-12-15)

## Owner authorization (read first — opencode never edits this block)

    PHASE: M3e (host only). The owner asked on 2026-12-15 for "the next most logical task"; the
           in-engine cutscene player is the M3 item still unbuilt that needs no art and no guest
           (GDD v3 M3 row: "in-engine cutscene player"; art bible E2: "in-engine cutscenes by M3").
           M3d (978ebd7) is the last feature commit; the engine build fix is merged as d0fc4a4.
    BOOTS GRANTED: 0
    LANE: none. Nothing in this round starts an AROS guest, writes to ~/Work/lanes/, or talks to a
           spike server.
    WRITE: ~/Work/Kitty/ — the repo at HEAD 5402a91 (tree hash pinned in script 0), only these
           new files: src/include/seq.h, src/seq/seq.cpp, tools/seq_parse.h, tools/seq_parse.cpp,
           tests/t-seq.cpp, and everything under tests/seq/ (the sequence fixtures, good and bad,
           their rooms and input logs); and the Makefile (additive only: the new objects, t-seq in
           TESTS, test and test-ubsan, engine object rules for src/seq/ in all four variants, and a
           new `aros-m3e` target modelled on `aros-m3d`; no existing rule changed).
           Every other file this round writes goes under build/m3e/ (reports, logs, scratch, plants).
    DO NOT EDIT: everything else, in particular src/sim/, src/include/ (except the new seq.h),
           src/level/, src/hub/, src/session/, src/snapshot/, src/input/, src/save/,
           src/platform/, src/app/, src/render/, every existing test and fixture directory
           (tests/rooms/, tests/rooms-bad/, tests/replays/, tests/hub/, tests/session/,
           tests/aros/, tests/m2/), every existing file in tools/, ~/Work/Kitty/Docs/,
           ~/Work/Kitty/llm-wiki/, README.md, LICENSE, every existing build/<round>/ directory.
           A fixture may *reference* an existing room by path (read-only).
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

Harness2 stops the run at 3 hours. In W0 write `build/m3e/report.md` as a skeleton with all seven
section headings, and fill each section the moment its material exists. Write each gate's census
line into `build/m3e/census.txt` as soon as the gate finishes. Don't re-run a passing gate without
a reason.

## Required reading and tools (before any edit; list each in report section 7)

1. **Skills.** Read and follow every relevant skill in `~/.claude/skills/`, at least:
   `karpathy-guidelines/SKILL.md` (small, surgical changes, verifiable criteria),
   `karpathy-llm-wiki/SKILL.md` (how to query the wikis), `aros-development/SKILL.md` (the AROS
   cross-build gates, "verify before you claim") and `aros-audit/SKILL.md` (S-v4a). If your client
   loads skills itself, use it; otherwise read the files.
2. **The Kitty llm-wiki** (`llm-wiki/` in the repo, read-only): start at `wiki/index.md`; read at
   least `wiki/game-design/gdd-v3.md`, `wiki/game-design/art-bible.md` (cutscenes, E2, E3),
   `wiki/process/m3-implementation.md` (M3d, and the engine build fix: why every new `src/`
   directory needs engine object rules), `wiki/engine/room-format.md` and
   `wiki/process/opencode-dispatch-lessons.md`. Read the raw GDD
   `raw/game-design/2026-10-31-gdd-v3.md` §4.2 (cutscenes and movie clips) and the M3 row of the
   milestone table. Full-text search `wiki/` and `raw/` for `cutscene`, `sequence`, `subtitle`,
   `replay`, `lv_replay`, `look level`, `skippable`.
3. **The Vulkan4AROS llm-wiki** (`~/Work/projects/Vulkan4Aros/llm-wiki/`, read-only): start at
   `index.md`; consult it for the AROS build facts the S-aros gate relies on (r12, ET_REL, und=0,
   `-ffixed-r12`). Where it and this prompt disagree, stop and report.
4. **The code you build on**: `src/level/level.cpp` (`lv_world_from_room`, `lv_replay`: the replay
   path a cutscene rides on), `src/include/sim_types.h` (`InputLine`, `InputLog`, `tick`,
   `hash_state`), `tools/kitty-hash.cpp` (the 2 B/tick log format and its reserved-bit check),
   `src/hub/hub.cpp`, `tools/hub_parse.cpp` and `tests/t-hub.cpp` (the newest module, parser and
   test in the house style: copy their shape), and the `aros-m3d` block of the `Makefile`.
5. **Internet research only where the wikis and sources fall short** (for example, how
   deterministic engines keep a skipped cutscene equal to a played one). Cite each fact you rely
   on (file:line or URL).
6. **The Vulkan4AROS audit script** (gate S-v4a below).

## What this task is

GDD v3 §4.2: in-engine cutscenes are "scripted sequences on the replay/input-log path", are
deterministic, identical on both tiers, and "skippable, subtitled from the locale catalogs". M3
needs the player for them. Nothing in the engine plays a scripted sequence yet.

M3e builds the player's simulation side only: a sequence definition (a room, Kitty's input log,
a length, and a timed cue track), its host-side parser, the per-tick player that drives the World
through the same `tick` the replay uses and fires cues, a skip that lands in exactly the state a
full play reaches, a hash, and tests. No rendering, no audio, no locale catalog loading (subtitles
are ids), no movie clips. `World`, `hash_state` and every existing hash stay exactly as they are.

## Verified facts (measured 2026-12-15 — don't re-derive, don't contradict)

| Fact | Measured |
|---|---|
| Repo | `~/Work/Kitty`, `main` at `5402a91` (tree `d1d5bbc4`), clean. M3d is `978ebd7`; the engine build fix `4d2e792` merged as `d0fc4a4`; M4c `dd43462`. |
| Host gates at HEAD | `make test` rc 0 (15 suites); `make test-ubsan` rc 0; `build/tools/kitty-lint src` rc 0; `tests/rooms/check.sh`: `CENSUS rooms pass=45 fails=0 blocked=0`, `ROOMS PASS`; `make linux` rc 0. |
| Suites | `t-sim checks=96`, 18 HASH lines; `t-snapshot checks=44`, 11; `t-input checks=60`, 5; `t-level checks=234`, 12; `t-flowfield checks=93`, 4; `t-session checks=44`, 10; `t-save checks=182`, 0; `t-hub checks=119`, 4. All `fails=0`. |
| Replay path | `src/level/level.cpp`: `lv_replay` builds the World with `lv_world_from_room(lv.world, lv.room)`, then `tick(lv.world, log->lines[i])` for each line, then `hash_state`. `InputLine { u8 dir; u8 fire; }`, `InputLog { const InputLine* lines; u32 count; }` (`sim_types.h:187`, `:396`). |
| Log format | `tools/kitty-hash.cpp`: the default log is 2 B/tick pairs (dir, fire); a reserved bit set (`pair[0] & 0xF0` or `pair[1] & 0xFE`) is refused. |
| Tick rate | `TICKS_PER_CELL = 8` for 6.25 cells/s, so 50 ticks per second; 60 s is 3000 ticks. |
| Engine builds | `ENGINE_SRC` finds every `src/*.cpp`; each `src/<dir>/` needs `build/{linux,linux-debug,aros,aros-debug}/obj/<dir>/%.o` rules, or `make linux` / `make aros` break (M4a's `src/session/` did exactly that, fixed in `4d2e792`). |
| AROS build | `. Docs/Development/aros-env.sh`; `make aros-m2 aros-m3a aros-m4a aros-m3d` → four `PASS` lines; each `aros-gates:` line at `und=0 r12=0`. `make aros` rc 0. |
| Vulkan4AROS audit baseline | `cd ~/Work/projects/Vulkan4Aros && bash scripts/aros_audit.sh` at `4ea8b682`: rc 0, `Audit complete: 0 error(s), 0 warning(s)`. In M3d's run the sandbox denied that directory; if it does again, the gate is BLOCKED (the owner's reviewer runs it). |

## Design deltas (D140–D144 are new — implement exactly; list them in the report)

**D140 — the sequence definition and its parser.** `tools/seq_parse.{h,cpp}` parses a `.kseq`
text file into a `SeqDef` (declared in `src/include/seq.h`), in `hub_parse`'s style: one
line-numbered Guru line on the first error, then `false`. Grammar, one item per line, `;` starts a
comment:

    SEQ <name>
    ROOM <path>                 ; an ordinary room file, compiled with room_compile_file
    LOG <path>                  ; Kitty's input: 2 B/tick pairs, the kitty-hash default format
    LEN <ticks>                 ; 1..3000 (60 s at 50 Hz); ticks past the log's end get idle input {0,0}
    CUE <tick> SUB <id>         ; show subtitle id 1..65535 (the catalog lookup is a later round)
    CUE <tick> CLEAR            ; hide the subtitle
    CUE <tick> CAM <x>,<y>      ; camera focus cell, inside the room
    CUE <tick> LOOK <level>     ; look level 1..4

Refuse, each with its own Guru message: a missing `SEQ`, `ROOM`, `LOG` or `LEN`; an unknown
keyword or cue kind; `LEN` of 0 or above 3000; a log that can't be read, isn't whole 2 B pairs,
has a reserved bit set, or is longer than `LEN`; a cue tick of 0 or above `LEN`; cue ticks that
go down (equal ticks are allowed and keep file order); more than 64 cues; `SUB 0`; a `CAM` cell
outside the room; a `LOOK` outside 1..4.

**D141 — the player (`src/seq/seq.cpp`).** `SeqState` lives outside `World`: `tick`, `cue` (index
of the next unfired cue), `sub` (0 = none), `cam_x`, `cam_y`, `look` (0 = unchanged), `done`.
`seq_start(SeqState&, const SeqDef&, World&, const RoomBin&)` builds the World with
`lv_world_from_room`, sets `tick = 0`, `cue = 0`, `sub = 0`, the camera on the room's spawn cell,
`look = 0`, `done = 0`. `seq_tick(SeqState&, const SeqDef&, World&, SeqFrame*)` does nothing when
`done`; otherwise:

1. takes line `tick` of the log, or `{0,0}` past its end, and calls `tick(World&, line)`;
2. `tick += 1`;
3. fires, in file order, every cue whose tick equals the new `tick`: `SUB` sets `sub`, `CLEAR`
   sets `sub = 0`, `CAM` sets `cam_x, cam_y`, `LOOK` sets `look`; each fired cue's index goes
   into the `SeqFrame` (fixed array, with a count) so a renderer can react to it;
4. `done = 1` when `tick == LEN`.

So a cue at tick t is visible in the state right after the t-th `seq_tick`.
`seq_skip(SeqState&, const SeqDef&, World&)` runs `seq_tick` until `done`, discarding the frames:
skipping is the same code path, never a shortcut. Integer only, fixed arrays, no allocation, no
globals with constructors, no libm: `kitty-lint src` must pass.

**D142 — the sequence hash.** `seq_hash(const SeqState&)` → `u64` FNV-1a over values, not raw
struct bytes, in this order: `tick, cue, sub, cam_x, cam_y, look, done`, with the FNV-1a 64
constants the sim's hash uses. Separate from `hash_state`; nothing in `World` changes.

**D143 — the fixtures and tests.** `tests/seq/seq_v0.kseq` with its log (and a room, or a
read-only reference to an existing one): `LEN` between 500 and 3000, a log shorter than `LEN`, at
least 8 cues using all four kinds, two cues on one tick. `tests/seq/bad/` holds one fixture per
D140 refusal. `tests/t-seq.cpp` checks, at least:

- every bad fixture is refused with its own Guru line (file and line number);
- a hand-checked cue table, written into the test as constants: after each `seq_tick`, the
  expected `sub`, `cam_x, cam_y`, `look` and fired-cue indices on the ticks around every cue;
- the replay path: after a full play, `hash_state` of the World equals `lv_replay` of the same
  log padded with idle lines to `LEN`;
- skip: `seq_skip` from tick 0, and `seq_tick` for 137 ticks then `seq_skip`, both give the same
  `hash_state` and `seq_hash` as a full play; a second skip or tick after `done` changes nothing;
- two full plays give the same hashes;
- `seq_hash` changes when any one of `tick, cue, sub, cam_x, cam_y, look, done` changes.

At least four `HASH seq.<case> <16 hex>` lines, in case order.

**D144 — builds.** Add `t-seq` to `TESTS`, `test` and `test-ubsan`; engine object rules for
`src/seq/` in all four variants (so `make linux` and `make aros` keep building); and an `aros-m3e`
target that cross-builds `build/aros-m3e/t-seq` modelled on `aros-m3d` (the `$(aros-gate)` check,
`und=0 r12=0`) and prints `AROS-M3E PASS`. Don't add anything to `tests/aros/`: a guest run is a
later round with its own grant.

## Work items

1. **W0** — script 0 (`build/m3e/s0.sh`): record HEAD and tree, check both equal the pins, and that
   `git status --porcelain` is empty; make `build/m3e/base/` from `git archive 5402a91` and build
   its suites and tools there for the S-hash baselines. Write the report skeleton.
2. **W1** — the reading in "Required reading and tools", with notes for report section 7.
3. **W2** — D140 (the parser and the bad fixtures).
4. **W3** — D141 and D142 (the player and the hash), then D143 (fixtures and tests).
5. **W4** — D144, the plants, the gates, the census, the report.

## Known-bad plants (under `build/m3e/plant/`, applied to a copy, never left in the tree)

Each must make `t-seq` FAIL: (a) cues fire one tick late; (b) past the log's end the last line
repeats instead of idle input; (c) `seq_skip` applies the cues but doesn't tick the World;
(d) the parser accepts cue ticks that go down; (e) `seq_hash` leaves out `look`.

## Acceptance gates (each output in `build/m3e/logs/<name>.out`)

| Gate | Command | PASS when |
|---|---|---|
| S0.pin | script 0 | HEAD `5402a91`, tree `d1d5bbc4…` recorded; tree clean at start (stops the round on FAIL) |
| S-host | `make test` | rc 0, every suite rc 0, `t-seq` among them |
| S-ubsan | `make test-ubsan` | rc 0, `t-seq` among them |
| S-lint | `build/tools/kitty-lint src` (after `make tools`) | rc 0 |
| S-engine | `make linux` and `make linux-debug` | both rc 0, and `build/linux/kitty` links `src/seq/seq.cpp`'s object |
| S-hash | HASH lines of `t-sim`, `t-snapshot`, `t-input`, `t-level`, `t-flowfield`, `t-session`, `t-hub`, and `make replays` output | byte-identical to `build/m3e/base/`; any change is a FAIL |
| S-rooms | `tests/rooms/check.sh` | `CENSUS rooms pass=45 fails=0 blocked=0` and `ROOMS PASS`, unchanged from the baseline |
| S-seq | `build/tests/t-seq`, run twice | rc 0, `fails=0`, at least 4 `HASH seq.*` lines, both runs byte-identical |
| S-golden | the D143 cue table | its constants appear in `t-seq.cpp` and its checks pass; the report shows the table and how it was worked out by hand |
| S-canfail | each plant | every plant FAILs `t-seq`; the count equals the number of plants (5) |
| S-aros | `. Docs/Development/aros-env.sh && make aros aros-m2 aros-m3a aros-m4a aros-m3d aros-m3e` | `make aros` rc 0; `AROS-M2 PASS`, `AROS-M3A PASS`, `AROS-M4A PASS`, `AROS-M3D PASS`, `AROS-M3E PASS`; every `aros-gates:` line at `und=0 r12=0` |
| S-v4a | `cd ~/Work/projects/Vulkan4Aros && bash scripts/aros_audit.sh` (read-only; temp files only under /tmp) | runs to its summary line and reads `0 error(s), 0 warning(s)`, or its ERROR lines are only environment errors that also appear at `4ea8b682` on a re-run (say which); if it can't run in the sandbox: BLOCKED with the reason, never PASS |

`build/m3e/census.txt` lists every gate line verbatim and ends
`CENSUS chain ok gates=<n> pass=<n> fails=<n> blocked=<n>`.

## Report (`build/m3e/report.md`)

1. The census, copied from `census.txt`.
2. FAIL and BLOCKED gate lines, copied, nothing appended.
3. D140–D144 as implemented, one line each with file paths; line counts per new file; the
   `seq_v0` sequence (room, length, cues) in words.
4. Each plant: what it changes, the case it breaks, the FAIL line.
5. Files changed, from `git status --porcelain`, and the full `git diff --stat`.
6. Departures from this prompt: each one, or "none".
7. Reading and research: each skill read, each wiki article read (both wikis), each design source,
   web page or file relied on, with the fact it gave.

## Stop conditions

Stop the round and report when: script 0 fails; any step would need something outside the
authorization block; S-hash shows any change; or a test exposes a defect in existing `src/`
(for example in `level.cpp` or `sim.cpp`): keep the test, mark FAIL, report the line; don't fix
it.
