# M4c dispatch prompt: the forkjoin gate fix, the solver's FORK/JOIN edges, the fork-aware replay (host only)

> Source: `Docs/Development/dispatch/m4c_forkjoin_fix_opencode_prompt.md` and the Harness2 launch, Kitty
> session, 2026-12-15
> Collected: 2026-12-15
> Published: 2026-12-15

Owner request (2026-12-15): "dispatch the next most logical task to Opencode, use the step 5
preview model. Make sure it uses all relevant skilss, consults the LLM-wiki, consults the
vulkan4aros llm-wiki, uses the vulkan4aros audit script when appropriate and does research on the
internet if needed".

Offered two rounds (M4c, the forkjoin fix; Hub v0, M3's last flowfield piece), the owner chose
"M4c forkjoin fix (Recommended)", whose option text read: "Approve the sim rule: a clone is exempt
from the closed-gate block on G_FORKJOIN cells. Unblocks r43, the solver's fork edges and the
Ch2–3 chapters."

Launch: `tools/h2/h2_dispatch_launch.sh --task Docs/Development/dispatch/m4c_forkjoin_fix_opencode_prompt.md
--out build/m4c-run --model nvidia/stepfun-ai/step-5-preview`. The launcher reported
`ref a6e253d26d38cc32a1cdd91115db243ddc4a11db, model nvidia/stepfun-ai/step-5-preview`, harvest
`build/m4c`, `secs=10800`; Harness2 session `ses_d873d7806ffeu9uO7D0ykuUeDZ`.

Baselines measured before the dispatch (2026-12-15, `main` at `a6e253d`): t-sim checks=96 with 18
HASH lines, t-snapshot 44 / 11, t-input 60 / 5, t-level 234 / 12, t-flowfield 93 / 4, t-session
36 / 8; 12 rooms in tests/rooms/; Vulkan4AROS audit at `6b4954b2`: `Audit complete: 0 error(s),
0 warning(s)`.

The prompt as dispatched:

# opencode prompt — Kitty: Core Awakening, **M4c** (host only: the forkjoin gate fix, the solver's FORK/JOIN edges, the fork-aware replay) (2026-12-15)

## Owner authorization (read first — opencode never edits this block)

    PHASE: M4c (host only). The owner chose this round on 2026-12-15 ("M4c forkjoin fix"),
           approving the sim rule in D130: a clone is exempt from the closed-gate block on a
           G_FORKJOIN cell. M4a (18d6904) found the defect; M3b (37c3532) is the last code commit.
    BOOTS GRANTED: 0
    LANE: none. Nothing in this round starts an AROS guest, writes to ~/Work/lanes/, or talks to a
           spike server.
    WRITE: ~/Work/Kitty/ — the repo at HEAD a6e253d (tree hash pinned in script 0), only:
           src/sim/sim.cpp (D130 only: the move_actor clone exemption, nothing else),
           src/session/session.h and src/session/session.cpp (D132: additive — one entry that takes
           an InputLine; no existing behaviour changed), tools/solve.cpp and tools/solve.h (D131),
           tools/kitty-solve.cpp (D131: the log writer for fork solutions, if needed),
           tools/kitty-hash.cpp (D132: the --session mode, additive), tests/t-session.cpp (D133),
           tests/rooms/r43_forkjoin.room (new, D134), tests/rooms/check.sh (D134: the census count
           from the room count, and the r43 replay through --session), and the Makefile (new
           objects and links only: kitty-hash and kitty-solve linking the session; no other rule
           changed). tests/session/r43_forkjoin.room is deleted when tests/rooms/ gains it (D134).
           Every other file this round writes goes under build/m4c/ (reports, logs, scratch, plants).
    DO NOT EDIT: everything else, in particular src/snapshot/, src/include/, src/input/,
           src/level/, src/save/, src/platform/, src/app/, src/render/, tests/t-sim.cpp,
           tests/t-snapshot.cpp, tests/t-input.cpp, tests/t-level.cpp, tests/t-flowfield.cpp,
           tests/t-save.cpp, tests/rooms/r01_*.room through r12_*.room (every existing room),
           tests/rooms-bad/, tests/replays/, tests/aros/, tests/m2/, tools/room_parse.*,
           tools/goalfield.*, tools/kitty-cc.cpp, ~/Work/Kitty/Docs/, ~/Work/Kitty/llm-wiki/,
           README.md, LICENSE, build/m0*/, build/m2/, build/m3a/, build/m3b/, build/m4a/.
    BUILDS: host g++ through the repo Makefile. The AROS cross-build only through the Makefile, with
           the toolchain from the environment (`. Docs/Development/aros-env.sh`); compile and link
           only, never run on a guest.
    RUN: the repo's binaries and tests; the gates below exactly as specified; read-only shell
           commands; the Vulkan4AROS audit script (S-v4a) exactly as specified.
    VULKAN4AROS REPO, ~/Work/aros-up/, ~/Work/Opencode/, ~/.claude/: READ-ONLY.
    GIT: read-only (status, log, show, diff, rev-parse, ls-files). No commit, reset, checkout,
           restore, switch, branch, stash, tag, merge, rebase, push, or anything that moves HEAD,
           the index or a ref, for any reason. The owner commits after review. (D134's move of
           r43 is a plain file write and delete, not `git mv`.)
    PACKAGES: install nothing. WEB: read-only research allowed; post nothing, download no binaries.

Don't ask for, infer, widen or grant any authorization yourself. If the work seems to need
something outside this block, stop that item, mark it FAIL or BLOCKED, and list it in the report.

## Required reading and tools (before any edit; list each in report section 7)

1. **Skills.** Read and follow every relevant skill in `~/.claude/skills/`, at least:
   `karpathy-guidelines/SKILL.md` (small, surgical changes, verifiable criteria),
   `karpathy-llm-wiki/SKILL.md` (how to query the wikis), `aros-development/SKILL.md` (the AROS
   cross-build gates, "verify before you claim") and `aros-audit/SKILL.md` (S-v4a). If your client
   loads skills itself, use it; otherwise read the files.
2. **The Kitty llm-wiki** (`llm-wiki/` in the repo, read-only): start at `wiki/index.md`; read at
   least `wiki/process/m4-implementation.md`, `wiki/engine/room-format.md`,
   `wiki/process/open-questions.md`, `wiki/process/opencode-dispatch-lessons.md`, and the GDD
   v2/v3 pages for the FORK and JOIN rows. Full-text search `wiki/` and `raw/` for `forkjoin`,
   `JOIN`, `ForkRec`, `FORK_TICKS`, `kitty-hash`, `lv_replay`, `solver`, `PAR`.
3. **The Vulkan4AROS llm-wiki** (`~/Work/projects/Vulkan4Aros/llm-wiki/`, read-only): start at
   `index.md`; consult it for the AROS build facts the S-aros gates rely on (r12, ET_REL, und=0,
   `-ffixed-r12`). Where it and this prompt disagree, stop and report.
4. **The design sources**: the engine design rev 5 raw (`llm-wiki/raw/engine-design/`) §5.2 (gate
   evaluation) and the clone/fork sections, and `build/m4a/report.md` section 6 (the defect and
   the replay-currency gap). Quote the lines you rely on in report section 7.
5. **Internet research only where the wikis and sources fall short** (for example, search-bound
   techniques for the solver's thread enumeration). Cite each fact you rely on (file:line or URL).
6. **The Vulkan4AROS audit script** (gate S-v4a below).

## What this task is

M4a (`18d6904`) built the session's FORK/JOIN, and its gates caught a defect in `src/sim/`: the
forkjoin gate can never open. `move_actor` refuses every actor's entry to a closed gate cell,
while `gate_open`'s `G_FORKJOIN` case opens only when a live clone stands on that cell, so the
clone can never arrive. `r43_forkjoin` is therefore unsolvable, the solver's FORK/JOIN edges
(M4a's D127) were deferred, and `r43` stays out of `tests/rooms/`. M4a also found that a forked
timeline can't round-trip through `kitty-hash`: the 4 B/tick log is replayed by ticking every
line, but the world pauses while a recording is open, and the join needs the session's clone
spawn and feed.

M4c closes all three, nothing else: the owner-approved sim rule (D130), the solver's fork edges
(D131), a session-driven replay in `kitty-hash` (D132), the tests (D133), and `r43` promoted into
the room census (D134). The Ch3 merge-back and thread-cycle stay out of scope.

## Verified facts (measured 2026-12-15 — don't re-derive, don't contradict)

| Fact | Measured |
|---|---|
| Repo | `~/Work/Kitty`, `main` at `a6e253d` (tree `c4918324`), clean, equal to `origin/main`. M4a is `18d6904`; `r43` became a tracked fixture in `c55703b` (`tests/session/r43_forkjoin.room`); M3b is `37c3532`. |
| Host gates at HEAD | `make test` rc 0 (15 suites); `make test-ubsan` rc 0; `kitty-lint src` rc 0; `tests/rooms/check.sh`: `CENSUS rooms pass=42 fails=0 blocked=0`, `ROOMS PASS`. |
| Suites | `t-sim checks=96`, 18 HASH lines; `t-snapshot checks=44`, 11; `t-input checks=60`, 5; `t-level checks=234`, 12; `t-flowfield checks=93`, 4; `t-session checks=36`, 8 (one of them `forkjoin_defect`). All `fails=0`. |
| The defect | `src/sim/sim.cpp`: `gate_open` (line 82) `G_FORKJOIN` case — closed if any clone has `state == 3`; otherwise open only when every active clone's `cur_x | cur_y<<16 == g.pos` and at least one arrived. `move_actor` (line 104) blocks at a closed gate: lines 119–120 `u32 gi = gate_at(w, nx, ny); if (gi < MAX_GATES && !gate_open(w, gi)) { *phase = 0; return; }`. Clones move through the same `move_actor` in `clone_step` (line 181); the player at line 209. Step 5 (line 248) sets `holders` for `G_FORKJOIN` from `gate_open`. |
| Existing forkjoin tests | `tests/t-sim.cpp:225–248` spawns clones *on* the gate cell (no clone walks into it), so D130 must not change its hash; lines 539–600 set gate kinds by slot. `tests/t-session.cpp:308–333` is the `forkjoin_defect` case (clone blocked at (4,2), no win) with `hash_case("forkjoin_defect", …)`. |
| The room | `tests/session/r43_forkjoin.room`: `ROOM r43_forkjoin 12 5 ch2`, `SEED 0x7`, `PAR 120 1 1`, spawn 1,1, `GATE g1 forkjoin pos=5,2`, `WIN exit pos=10,1`. Intended solution: walk to (4,2), fork, record one cell east onto the gate, commit, walk through. |
| Session | `src/session/session.cpp:156` `session_tick`: reads the line from `in_next(s.in, …)`; while recording (`fork_slot != SESSION_NO_SLOT`) a fire press edge joins, otherwise the line goes to `snap_fork_put` and the World does not tick; the 500-tick cap (`FORK_TICKS`) joins by itself. Outside a recording it feeds clones, logs the line, ticks, and opens a recording when `fire_hold >= PIE_HOLD_TICKS` (25) in a room with a forkjoin gate (`verb_commit(..., V_FORK_COMMIT, ...)`). |
| Solver | `tools/solve.cpp` (353 lines): macro-move search over real Worlds (8-tick held direction, 25-tick verb hold, 1-tick wait), memo + F4 goal-distance bound, budgeted (INCONCLUSIVE, never hangs). No fork or clone edge. `kitty-solve` on r43: `min_ticks=0 … status=FAIL`. `kitty-solve --log FILE` writes the solution log. |
| Census script | `tests/rooms/check.sh`: per room H3.solve + H2.replay (`kitty-hash` replays the solver's log to the solver's hash); final line hardcodes `pass=$((12*3+6))`. |
| AROS build | `. Docs/Development/aros-env.sh`; `make aros-m2` → `AROS-M2 PASS`, `make aros-m3a` → `AROS-M3A PASS`, `make aros-m4a` → `AROS-M4A PASS` (`build/aros-m4a/t-session`), each `aros-gates:` line at `und=0 r12=0`. |
| Vulkan4AROS audit baseline | `cd ~/Work/projects/Vulkan4Aros && bash scripts/aros_audit.sh` at `6b4954b2`: rc 0, `Audit complete: 0 error(s), 0 warning(s)`. |

## Design deltas (D130–D134 are new — implement exactly; list them in the report)

**D130 — a clone may enter a closed forkjoin cell (the owner's rule).** In `move_actor`, a closed
gate still blocks every actor, except that a **clone** moving onto a **`G_FORKJOIN`** cell is not
blocked: the barrier is where threads meet (GDD JOIN row: "Join Gates open only when every live
thread has arrived"). The player stays blocked until the gate opens. Pass the actor's role into
`move_actor` explicitly (for example a `bool clone` parameter); no other gate kind, no other rule,
and nothing else in `src/sim/` changes. The `World` layout doesn't change.

**D131 — the solver's FORK and JOIN edges (M4a's D127, now verifiable).** In a room with a
forkjoin gate, `tools/solve.cpp` gains a fork edge beside the verb edges: the 25-tick fire hold
that opens the recording, a recorded thread of macro moves, and the fire press that commits it;
the edge's successor is the World after the session's join (the clone spawned and fed from the
fork moment). The search must stay bounded: cap the thread (macro moves and `FORK_TICKS`), keep
the memo and the F4 bound admissible, and keep "INCONCLUSIVE, never hangs". The edge's cost
counts the ticks the player spends, recording ticks included (the world is paused but the player's
time runs). The solution log is the **session-level** input stream: one `InputLine` per
`session_tick`, pause lines included. Use the session's own code (link `session.o`) for the
fork-edge successor, so the solver and the replay cannot disagree. Rooms without a forkjoin gate
must search exactly as before.

**D132 — the fork-aware replay.** `kitty-hash` gains `--session`: it loads the room into a
`Session` and drives `session_tick` with each log line, then hashes the session's World (the same
hash the solver reports). Add the smallest additive seam in `src/session/` that lets a caller hand
`session_tick` an `InputLine` (if `Input` already allows it, use that and add nothing). Default
mode (no `--session`) is unchanged byte-for-byte.

**D133 — the tests.** `tests/t-session.cpp`: replace the `forkjoin_defect` case with
`forkjoin_join`: the same drive, but the clone reaches the gate, `holders` becomes 1, the player
walks through and the room is won; its HASH line is `forkjoin_join`. Add a case that the player
alone is still blocked by a closed forkjoin gate, and one that a dead clone still keeps it shut.
Known-bad plants under `build/m4c/plant/` (applied to a copy, never left in the tree), each must
FAIL its case: (a) the exemption extended to every gate kind; (b) the exemption extended to the
player; (c) the solver's fork edge dropped (r43 FAIL); (d) `--session` replay skipping pause lines
(r43's H2 hash mismatch); (e) one flipped bit in r43's solution log (H2 FAIL).

**D134 — r43 joins the census.** Move the room to `tests/rooms/r43_forkjoin.room` (delete the
`tests/session/` copy; `t-session`'s `R43` path follows it), keep its grid, spawn, gate and win, set
its `PAR` from the solver's solution (exactly one fork), and update its header comment (the defect
is fixed). `tests/rooms/check.sh`: derive the census count from the number of rooms instead of
`12*3+6`, and replay a room with a forkjoin gate through `kitty-hash --session`; every other room's
replay is unchanged.

## Work items

1. **W0** — script 0 (`build/m4c/s0.sh`): record HEAD and tree, check both equal the pins, and that
   `git status --porcelain` is empty; make `build/m4c/base/` from `git archive a6e253d` and build
   its suites and tools there for the S-hash baselines.
2. **W1** — the reading in "Required reading and tools", with notes for report section 7.
3. **W2** — D130 and the `t-session` cases (D133), then the hash check.
4. **W3** — D132 (`--session`), then D131 (the solver edges).
5. **W4** — D134 (the room, its PAR, `check.sh`).
6. **W5** — the plants, the gates, the census, the report.

## Acceptance gates (each output in `build/m4c/logs/<name>.out`)

| Gate | Command | PASS when |
|---|---|---|
| S0.pin | script 0 | HEAD `a6e253d`, tree `c4918324…` recorded; tree clean at start (stops the round on FAIL) |
| S-host | `make test` | rc 0, every suite rc 0 |
| S-ubsan | `make test-ubsan` | rc 0 |
| S-lint | `build/tools/kitty-lint src` (after `make tools`) | rc 0 |
| S-hash | HASH lines of `t-sim`, `t-snapshot`, `t-input`, `t-level`, `t-flowfield`, `t-session`, and `make replays` output | byte-identical to `build/m4c/base/`, except `t-session`'s `forkjoin_defect` line replaced by `forkjoin_join` and the new D133 cases' lines; any other change is a FAIL |
| S-join | `build/tests/t-session` | rc 0, `fails=0`, checks > 36; the `forkjoin_join` case shows the win |
| S-rooms | `tests/rooms/check.sh` | `CENSUS rooms pass=45 fails=0 blocked=0` (13 rooms × 3 + 6) and `ROOMS PASS`; r01–r12 lines unchanged from the baseline run |
| S-solver | `build/tools/kitty-solve tests/rooms/r43_forkjoin.room` | `status=PASS` with exactly one fork; the PAR in the room equals the reported minimum |
| S-replay | for each of r01–r12: the solver's log through `kitty-hash` and through `kitty-hash --session` | both give the solver's hash (the session replay equals the plain replay on every fork-free room) |
| S-canfail | each D133 plant | every plant FAILs its case; the count equals the number of plants (5) |
| S-aros | `. Docs/Development/aros-env.sh && make aros-m2 aros-m3a aros-m4a` | `AROS-M2 PASS`, `AROS-M3A PASS`, `AROS-M4A PASS`; every `aros-gates:` line at `und=0 r12=0` |
| S-v4a | `cd ~/Work/projects/Vulkan4Aros && bash scripts/aros_audit.sh` (read-only; temp files only under /tmp) | runs to its summary line and reads `0 error(s), 0 warning(s)`, or its ERROR lines are only environment errors that also appear at `6b4954b2` on a re-run (say which); if it can't run in the sandbox: BLOCKED with the reason, never PASS |

`build/m4c/census.txt` lists every gate line verbatim and ends
`CENSUS chain ok gates=<n> pass=<n> fails=<n> blocked=<n>`.

## Report (`build/m4c/report.md`)

1. The census, copied from `census.txt`.
2. FAIL and BLOCKED gate lines, copied, nothing appended.
3. D130–D134 as implemented, one line each with file paths; line counts per changed file; the
   r43 solution (its fork, thread and PAR) in words.
4. Each plant: what it changes, the case it breaks, the FAIL line.
5. Files changed, from `git status --porcelain`, and the full `git diff --stat`.
6. Departures from this prompt: each one, or "none".
7. Reading and research: each skill read, each wiki article read (both wikis), each design source,
   web page or file relied on, with the fact it gave.

## Stop conditions

Stop the round and report when: script 0 fails; any step would need something outside the
authorization block; S-hash shows a change other than the allowed `t-session` lines; or a test
exposes a defect in existing `src/` outside the WRITE list (keep the test, mark FAIL, report the
line; don't fix it).
