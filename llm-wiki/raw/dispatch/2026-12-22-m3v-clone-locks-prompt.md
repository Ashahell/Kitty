# M3v dispatch prompt: clones can use Lock Pedestals in play

> Source: Docs/Development/dispatch/m3v_clone_locks_opencode_prompt.md (gitignored; this is the committed copy), dispatched in the Claude Code session
> Collected: 2026-12-22
> Published: 2026-12-22

On 2026-12-22 the owner asked to "dispatch the next most logical task to Opencode, same rules".
While choosing it, Claude found that M3u's clone rules cannot be reached in play. M3u's t-sim
cases and the reviewer's 37 scenarios fed the clones their lines directly, so they missed it.
Three gaps, measured at `f13c030`:

1. Any fire press while a FORK thread is being recorded ends the recording, so a pedestal press
   can never be in a clone's record.
2. A second FORK takes slot 0 again and overwrites the first clone, so two clones are never alive
   together.
3. After a FORK edge the solver seeds the clone with the wrong recorded thread (`walk` never
   copies the parent's threads to the next level). This is older than M3u.

The owner chose the rule for gap 1: "Hold fire ends it". In rooms with pedestals a tap is
recorded and holding fire for half a second ends the recording, the hold itself left out; rooms
without pedestals keep the press. Claude's choice: all three fixes apply only in lock rooms
(`WF_LOCKS`), so every existing room, replay and hash stays byte-identical.

Finding for the owner: with gap 3 fixed in every room, r22_fork_puzzle solves at `min_ticks=154
min_verbs=2 min_forks=1` against its PAR 180 4 2, so the room has a one-fork shortcut and fails
its check. The round leaves it alone; the owner chooses between a redesign and a lower PAR.

Claude tried the design in a throw-away prototype first: `make test` 22 suites rc 0, r26 solved
at `min_ticks=126 min_verbs=3 min_forks=1`, and a two-clone deadlock played through the session.
Deltas D227-D231: the lock-room recording, the slot rule, the solver, the t-session cases, the
room r26_clone_lock. Out of scope: drawing pedestals, clones and wait arrows, the engine loading
a room, r35_sema.

Launch: tools/h2/h2_dispatch_launch.sh with --out build/m3v-run, model
nvidia/qwen/qwen4-35b-a3b, ref f13c030bafcbcadab2743c05156426a1c8131591, harvest build/m3v,
started about 17:21. The prompt follows as dispatched.

---

# opencode prompt — Kitty: Core Awakening, **M3v** (host only: clones can use Lock Pedestals in real play — hold fire ends a recording in lock rooms, two clones live at once, the solver learns the recorded tap; one new room and a played two-clone deadlock) (2026-12-22)

## Owner authorization (read first — opencode never edits this block)

    PHASE: M3v (host only). M3u (27265b6) built the MUTEX Lock Pedestals in src/sim/ and proved
           them with hand-fed clones. Three gaps in the session and the solver keep a real player
           from ever seeing them work:
           (1) while a FORK thread is being recorded, any fire press ends the recording, so a
               pedestal press can never be in a clone's record;
           (2) a second FORK takes the first clone's slot and overwrites it, so two clones are
               never alive together and cannot deadlock;
           (3) after a FORK edge the solver replays the wrong recorded thread for the clone.
           On 2026-12-22 the owner chose the rule for (1): in rooms that have pedestals, a tap is
           recorded and **holding fire for half a second ends the recording**; the hold itself is
           left out of the record (GDD v3 §5.2: "Hold fire on a node = Forbid, grab Window, or
           confirm Fork"). Rooms without pedestals keep today's rule and stay byte-identical.
    BOOTS GRANTED: 0
    LANE: none. Nothing in this round starts an AROS guest, writes to ~/Work/lanes/, or talks to a
           spike server.
    GPU: host lavapipe only, always selected with
           VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.json on every command that creates a
           Vulkan instance. Never run anything on the NVIDIA or the AMD (RADV) driver; never
           unset or widen VK_DRIVER_FILES. If lavapipe can't run in the sandbox, S-frames is
           BLOCKED (never PASS) and the rest of the round goes on.
    WRITE: ~/Work/Kitty/ — the repo at HEAD f13c030 (tree hash pinned in script 0), only:
           src/session/session.h and src/session/session.cpp (D227, D228); tools/solve.cpp
           (D229); tests/t-session.cpp (D230, additive: new cases after the existing ones);
           tests/rooms/r26_clone_lock.room (new, D231); and in tests/replays/ only the six new
           files `make replays` writes for r24_lock, r25_two_locks and r26_clone_lock
           (.krpl and .hash). Every other file this round writes goes under build/m3v/.
    DO NOT EDIT: everything else, in particular src/sim/, src/include/, src/snapshot/, src/input/,
           src/level/, src/render/, src/app/, shaders/, data/, every existing room and replay,
           every existing test other than the additive t-session cases, tests/rooms/check.sh,
           tools/kitty-lint.rules, the Makefile, ~/Work/Kitty/Docs/, ~/Work/Kitty/llm-wiki/,
           README.md, LICENSE, every existing build/<round>/ directory.
    BUILDS: host g++ through the repo Makefile. The AROS cross-build only through the Makefile, with
           the toolchain from the environment (`. Docs/Development/aros-env.sh`); compile and link
           only, never run on a guest.
    RUN: the repo's binaries, tests and tools; build/linux/kitty only with --headless and the
           lavapipe VK_DRIVER_FILES above; the gates below exactly as specified; read-only shell
           commands; small analysis scripts you write under build/m3v/ (Python 3 standard library
           only, run with `python3 -I -B`); the Vulkan4AROS audit script (S-v4a) exactly as
           specified.
    VULKAN4AROS REPO, ~/Work/aros-up/, ~/Work/Opencode/, ~/.claude/, ~/.agents/: READ-ONLY.
    GIT: read-only (status, log, show, diff, rev-parse, ls-files, archive into build/m3v/). No
           commit, reset, checkout, restore, switch, branch, stash, tag, merge, rebase, push, or
           anything that moves HEAD, the index or a ref, for any reason. The owner commits after
           review.
    PACKAGES: install nothing. WEB: read-only research allowed; post nothing, download no binaries.

Don't ask for, infer, widen or grant any authorization yourself. If the work seems to need
something outside this block, stop that item, mark it FAIL or BLOCKED, and list it in the report.

## Time budget (read this first)

Harness2 stops the run at 3 hours. M3u ran out of time with most gates unrun, so:

- **No baseline build.** The baselines are files in `Docs/Development/dispatch/m3v_base/`:
  `hash_lines.txt` (84 sorted HASH lines), `replays.sha256` (44 files, checked from inside
  `tests/replays/`), `rooms_bin.sha256` (the 21 existing rooms compiled by `kitty-cc` without
  `--id`) and `rooms.out` (the 71 sorted GATE lines of `tests/rooms/check.sh`, all PASS).
- **Reading: at most 20 minutes before the first edit.** The code change is about 100 lines.
- In W0, write `build/m3v/report.md` as a skeleton with all seven section headings; fill each
  section the moment its material exists.
- Write each gate's census line into `build/m3v/census.txt` as soon as the gate finishes. When a
  gate is re-run, **replace** its line.
- **Start S-rooms in the background the moment D229 and D231 are final**, and run the other gates
  while it works. `check.sh` takes about 20 minutes in one piece. You may split it: for each room
  make `build/m3v/rooms/<room>/rooms/` holding a copy of `check.sh` and that one `.room`, with
  `build/m3v/rooms/<room>/rooms-bad` a symlink to `tests/rooms-bad`; set `KITTY_CC`,
  `KITTY_SOLVE`, `KITTY_HASH` to the built tools and `KITTY_ROOM_OUT` to a folder of its own; run
  at most 4 at a time, r33_join_merge first (alone it takes about 15 minutes; most others take
  seconds). The gate is then the union of the GATE lines.
- **Plants run only in a copy** (`build/m3v/plant/<name>/`), never in the live tree.
- **Every engine run sets its settings explicitly**: start each command with
  `env -u KITTY_FOG -u KITTY_POINTLIGHTS -u KITTY_RESOLUTION`.
- Comments in `src/` must not contain the word "new" or "delete" followed by a space: lint rule L7
  matches them even in a comment. Run `build/tools/kitty-lint src` after your first edit.
- End every file you write with a newline.

## Required reading and tools (list each in report section 7)

1. **Skills.** Read and follow every relevant skill in `~/.claude/skills/` and
   `~/.agents/skills/`, at least: `karpathy-guidelines`, `karpathy-llm-wiki` (how to query the
   wikis), `aros-development` (S-aros), `aros-audit` (S-v4a) and `aros-architecture` (its
   guardrails; run its archguard on your diff and report the result). If your client loads skills
   itself, use it; otherwise read the SKILL.md files.
2. **The Kitty llm-wiki** (`llm-wiki/` in the repo, read-only): start at `wiki/index.md`; read the
   M3u section of `wiki/process/m3-implementation.md`, the Fork/Join parts of
   `wiki/process/m4-implementation.md`, `wiki/process/opencode-dispatch-lessons.md`, and GDD v3
   `raw/game-design/2026-10-31-gdd-v3.md` §5.1–§5.3.
3. **The Vulkan4AROS llm-wiki** (`~/Work/projects/Vulkan4Aros/llm-wiki/`, read-only): start at
   `index.md`; consult it for the AROS build facts S-aros relies on. Report what you used with
   file and line, or say it records nothing relevant.
4. **The code you build on**: all of `src/session/session.cpp` and `session.h`; `snap_fork_*` in
   `src/snapshot/snapshot.cpp`; `in_next` in `src/input/input.cpp`; `clone_step` and `lock_step`
   in `src/sim/sim.cpp`; in `tools/solve.cpp` `ThreadSpec`, `thread_lines`, `session_seed`,
   `state_key`, `apply_fork`, `apply_macro` (M_TAP), `fork_thread`, `walk`, `write_log`, `search`;
   the drivers at the top of `tests/t-session.cpp`; `tools/kitty-hash.cpp` (`--session`).
5. **Internet research only where the wikis and sources fall short.** Cite each fact you rely on.
6. **The Vulkan4AROS audit script** (gate S-v4a below).

Out of scope (say so in the report, nothing more): drawing pedestals, clones or wait arrows; the
engine loading a room; the semaphore room r35; the same solver defect in rooms **without**
pedestals (see the facts: it changes r22's result, which is the owner's call).

## Verified facts (measured by Claude 2026-12-22, partly on a throw-away prototype of this design)

| Fact | Measured |
|---|---|
| Repo | `~/Work/Kitty`, `main` at `f13c030` (tree `cdd0c2c7`), clean. |
| Host gates at HEAD | `make shaders linux tools` rc 0; `make test` rc 0, 22 suites; 84 HASH lines; 44 replay files OK; 21 rooms, `CENSUS rooms pass=71 fails=0 blocked=0`. `tests/replays/` has no files yet for r24_lock and r25_two_locks. |
| Gap 1 at HEAD | In a room with a pedestal and a forkjoin gate: hold fire 25, record a walk to the pedestal, press fire → the recording closes (`joins == 1`), the clone's record holds no fire line, the pedestal stays free. |
| Gap 2 at HEAD | `session_fork_open` picks the lowest slot whose `fork_live` is 0, and a join clears `fork_live`, so every fork uses slot 0 and overwrites the clone that lives there. |
| Gap 3 at HEAD | In `walk`, the macro loop never copies `c.thr[c.cur_len]` to `c.thr[c.cur_len + 1]`, while the FORK edges tried just before it wrote other threads there. The next level therefore seeds the clone with the last thread enumerated. |
| Gap 3 in rooms without pedestals | Copying the threads in every session room changes r22_fork_puzzle from `min_ticks=180` (4 verbs) to `min_ticks=154 min_verbs=2 min_forks=1`, a room FAIL. So this round copies them **only in lock rooms**. |
| r26 with this design | `min_ticks=126 min_verbs=3 min_forks=1`, about 2,600 expansions, 6 s; `kitty-hash --session` reproduces the solver's hash and reports `ticks=82 win=1`. With `pedestal=3,1` removed: `status=FAIL` (11 s). |
| Existing rooms with this design | r21, r22, r24, r25 and r43 give the same solver hashes as at HEAD; `make test` 22 suites rc 0. |
| Headless frames at HEAD | `build/linux/kitty --headless --frames 300 --dump 0,30,150,299 --out DIR [--look build/look/l2.lookbin]`, rc 0, `validation_messages=0`: default `878c26097f01fc0c 107a3610eb71819a 43998564db836431 1934b465645ac710`; l2 `f2108fdf2f6d3ee0 b471796a113d7599 8608a5863ea0ab71 5ed26c61c9326524`. |
| AROS build | `. Docs/Development/aros-env.sh`; `make aros` rc 0; `make aros-m2 aros-m3a aros-m4a aros-m3d aros-m3e aros-m3f` → six `PASS` lines, every `aros-gates:` line `und=0 r12=0`. |
| Vulkan4AROS audit | `bash ~/Work/projects/Vulkan4Aros/scripts/aros_audit.sh` (its tree moves; any commit): `Audit complete: 0 error(s), 0 warning(s)`. If it can't run, the gate is BLOCKED. |

If your result disagrees with an r26 number above, look for the difference in your code first; if
it still disagrees after 20 minutes, report both numbers and go on.

## Design deltas (D227–D231 are new — implement exactly; list them in the report)

"Lock room" means `world.head.flags & WF_LOCKS`. **Every rule below runs only in a lock room**;
in any other room each line of the session and the solver behaves exactly as today.

**D227 — the recording in a lock room** (`session_tick`'s RECORDING branch). Three more `u32`
fields in `Session` (cleared in `session_load_room`; the first two also in `session_fork_open`):
`rec_armed` (fire was up since the recording opened), `rec_hold` (length of the record's trailing
run of fire lines), `fire_spent` (the hold that ended a recording is still down). Per line:

1. Fire up: `rec_armed = 1`, `rec_hold = 0`; record the line.
2. Fire down and not armed (the FORK hold is still down): record the line with `fire = 0`, so the
   opening hold is never a press in the clone's thread.
3. Fire down and armed: `rec_hold++`. Below `PIE_HOLD_TICKS` record the line as it is (a tap).
   At `PIE_HOLD_TICKS` this line is not recorded, the `PIE_HOLD_TICKS - 1` fire lines before it
   are cut from `rec_len` and from `ring.fork_len[slot]`, `fire_spent = 1`, and `session_join`
   commits. Directions held during that hold are cut with it.
4. The `FORK_TICKS` cap still commits by itself; set `fire_spent` if fire is down then.
5. `fire_spent` is cleared by the first line with fire up, in every state; while it is set the
   FORK gesture does not open a recording. So the hold that ends one recording never starts the
   next one. `prev_fire` is kept up to date as today.

**D228 — two clones alive.** In a lock room `session_fork_open` takes the lowest slot that has no
open recording **and no active clone** (`world.clone[i].active == 0`). With no such slot it
refuses, as it does today at the cap. Update the comment that describes the slot rule.

**D229 — the solver in a lock room with a forkjoin gate** (a file-level flag set in `search`;
false in every other room):

- **The thread copy (gap 3):** before `walk` recurses from the macro loop, copy the whole
  `c.thr[c.cur_len]` row to `c.thr[c.cur_len + 1]`.
- **A thread tap:** thread move `5` = two lines, fire down then fire up, no direction. The threads
  enumerate moves 0..5 there and 0..4 everywhere else. Each tap in a thread counts as 1 verb.
- **Every edge ends with fire up**, so an edge never depends on the edge before it:
  the FORK edge is 25 hold lines, 1 fire-up line (recorded, so the thread starts with one idle
  line), the thread, 25 hold lines, 1 fire-up line; its cost is all of those lines.
  `M_TAP` through the session is 2 lines (down, up), cost 2, 1 verb. The plain path (r24, r25)
  keeps its 1-tick `M_TAP`.
- **The seed:** `session_seed` also zeroes `g_sess.in`, `prev_fire` and `fire_spent`, and rebuilds
  each live clone's record with its leading idle line and with the tap's fire line.
- **The slot:** a lock room can have several live clones, so take the slot from
  `g_sess.fork_slot` while the recording is open, not from a second search after the join. (Every
  other room uses slot 0 either way.)
- **The state key** also carries each clone's `flags` (its wait and its last fire bit).
- **`write_log`** writes exactly those lines: `V_FORK_COMMIT` on the 25th opening hold line and
  `V_JOIN_WAIT` on the 25th closing hold line, as today's records carry them.

**D230 — t-session cases** (appended; the existing output lines unchanged). Use the file's own
drivers and build this room in memory or parse it from a file you write under `build/m3v/` only
if the test never needs that file (the test must run from a clean checkout):

```
############        SPAWN 1,2
#......#####        GATE m1 mutex pos=7,2 pedestal=4,1
#..........#        GATE m2 mutex pos=8,2 pedestal=4,3
#......#####        GATE f1 forkjoin pos=9,2
############        WIN exit pos=10,2
```

New HASH lines, only these: `HASH session.lock_record`, `HASH session.lock_deadlock`,
`HASH session.lock_order`. Check:

- **Tap recorded:** a tap on a pedestal inside a recording leaves the recording open and is in
  the record; after the commit the clone takes that pedestal and its door opens.
- **Hold ends it:** 24 fire lines leave the recording open, the 25th closes it; the record's
  length is the length before the hold; fire held 40 more ticks opens no recording; after a
  release a 25-tick hold does open one.
- **The opening hold is not a press:** fork while standing on nothing, keep fire down 10 more
  ticks into the recording: those lines are recorded with fire 0, and the clone presses nothing.
- **Limits (one test at each):** the 500-line cap still commits by itself in a lock room, also
  when fire is down at the cap; with 16 active clones a further fork is refused and no clone's
  record or cell changes.
- **Rewind:** a rewind to before the fork during a lock-room recording discards it, and a fresh
  recording then starts clean (`rec_armed`, `rec_hold` zero).
- **A played deadlock:** clone 0 is recorded to take A (4,1), wait, walk to B (4,3) and tap;
  clone 1 to take B, wait, walk to A and tap. Both clones are alive in slots 0 and 1 at once;
  within 200 idle ticks `lock_deadlock` is true and `lock_waits` returns `{2, 1, 3}` and
  `{3, 0, 2}`; 100 more ticks change neither cursor.
- **Lock order avoids it:** the same two clones, both taking A before B and both returning B then
  A: no deadlock on any tick, and both locks are free at the end.
- **Other rooms:** in r43 a fire press during a recording still commits on that press.

**D231 — `tests/rooms/r26_clone_lock.room`** (ch4). The clone takes the lock for Kitty: the
pedestal is behind the forkjoin gate, where Kitty cannot walk alone. A comment header in the style
of r24_lock, then exactly:

```
ROOM r26_clone_lock 8 5 ch4
SEED 0x26
PAR 126 3 1
GRID
########
#...####
#.######
#......#
########
ENDGRID
SPAWN 1,1
GATE f1 forkjoin pos=2,1
GATE m1 mutex pos=3,3 pedestal=3,1
WIN exit pos=6,3
```

## Work items

1. **W0** — script 0 (`build/m3v/s0.sh`): record HEAD and tree, check both equal the pins and that
   `git status --porcelain` is empty. Write the report skeleton.
2. **W1** — the reading (at most 20 minutes); fill report section 7.
3. **W2** — D227, D228, D230; S-lint, S-host, S-session, **S-hash**.
4. **W3** — D229, D231; S-solve; start S-rooms in the background.
5. **W4** — S-replays, S-cc, S-ubsan, S-frames, S-aros, S-v4a, the plants, S-clean; then the
   census and the report.

## Known-bad plants (each in its own copy under `build/m3v/plant/<name>/`, never in the live tree)

(a) the closing hold's fire lines are not cut from the record → t-session FAILs; (b) the slot rule
ignores active clones → the played-deadlock case FAILs; (c) `fire_spent` is never set → the "opens
no recording" check FAILs; (d) the solver's thread copy is removed → r26 no longer solves at 126.
S-canfail needs all four; each is a one-line change and only its own test needs to run.

## Acceptance gates (each output in `build/m3v/logs/<name>.out`)

| Gate | Command | PASS when |
|---|---|---|
| S0.pin | script 0 | HEAD `f13c030`, tree `cdd0c2c7…` recorded; tree clean at start (stops the round on FAIL) |
| S-lint | `build/tools/kitty-lint src` | rc 0 |
| S-host | `make test` | rc 0, every suite rc 0 (22 suites) |
| S-session | `build/tests/t-session`, run twice | rc 0, `fails=0`, the D230 checks among them, both runs byte-identical |
| S-hash | the sorted HASH lines of every suite, without the three new `session.lock_*` lines | equal to `m3v_base/hash_lines.txt` (84 lines) — **a stop gate** |
| S-solve | `build/tools/kitty-solve tests/rooms/r26_clone_lock.room --log L`, `kitty-cc`, `kitty-hash … --session`; then a copy without `pedestal=3,1` | `min_ticks=126 min_verbs=3 min_forks=1 status=PASS`; the replay's hash equals the solver's and `win=1`; the copy gives `status=FAIL` |
| S-rooms | `tests/rooms/check.sh`, whole or split as above | no FAIL or BLOCKED line; every GATE line of `m3v_base/rooms.out` present and PASS; H2.replay, H2.known-bad and CC.self-load PASS for r26_clone_lock (H3.solve prints a line only when it fails) |
| S-replays | `make replays` (run it once, after S-rooms) | rc 0; `sha256sum -c m3v_base/replays.sha256` inside `tests/replays/`: 44 OK; `git status --porcelain tests/replays` lists only the six files the WRITE line allows |
| S-cc | `kitty-cc` (no `--id`) on each of the 21 existing rooms into one folder, then `sha256sum -c m3v_base/rooms_bin.sha256` there | 21 OK |
| S-ubsan | `make test-ubsan` | rc 0 |
| S-frames | headless frames default and `--look build/look/l2.lookbin` | prefixes equal the fact exactly, `validation_messages=0` |
| S-canfail | plants (a)–(d) | each FAILs its check |
| S-clean | `git diff --stat` and `git status --porcelain` before and after the plants | identical |
| S-aros | `. Docs/Development/aros-env.sh && make aros aros-m2 aros-m3a aros-m4a aros-m3d aros-m3e aros-m3f` | `make aros` rc 0; six `PASS` lines; every `aros-gates:` line `und=0 r12=0` |
| S-v4a | `bash ~/Work/projects/Vulkan4Aros/scripts/aros_audit.sh` (read-only; temp files only under /tmp) | runs to its summary line with 0 errors; if it can't run: BLOCKED with the reason, never PASS |

`build/m3v/census.txt` lists one line per gate (the latest run only) and ends
`CENSUS chain ok gates=<n> pass=<n> fails=<n> blocked=<n>`.

## Report (`build/m3v/report.md`)

1. The census, copied from `census.txt`.
2. FAIL and BLOCKED gate lines, copied, nothing appended.
3. D227–D231 as implemented, one line each with file paths; line counts per file; the three
   `HASH session.lock_*` lines; r26's solver line and its log's run-length summary.
4. Each plant: what it changes, the gate it breaks, the FAIL line.
5. Files changed, from `git status --porcelain`, and the full `git diff --stat`.
6. Departures from this prompt: each one, or "none".
7. Reading and research (at most 40 lines): each skill read, each wiki article read (both wikis),
   each design source, web page or file relied on, with the fact it gave.

## Stop conditions

Stop the round and report when: script 0 fails; any step would need something outside the
authorization block; S-hash shows any change to the 84 baseline lines, or an existing room's
solver hash or compiled bytes change, and you can't find the cause in your own change within 20
minutes; or a test exposes a defect in existing `src/` or `tools/` outside D227–D229: keep the
test, mark FAIL, report the line; don't fix it.
