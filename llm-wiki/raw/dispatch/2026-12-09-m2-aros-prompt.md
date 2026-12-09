# M2 AROS prompt

> Source: Docs/Development/dispatch/m2_aros_opencode_prompt.md
> Collected: 2026-12-09
> Published: 2026-12-09

# opencode prompt — Kitty: Core Awakening, **M2** (M1 on AROS unchanged: H7 hash equality, H2 on both platforms, CopperForge engine) (2026-12-09)

## Owner authorization (read first — opencode never edits this block)

    PHASE: M2a (host only). M2b (guest) starts only after the owner reviews M2a and raises
           BOOTS GRANTED in this block. Until then every guest gate is BLOCKED, never PASS.
    BOOTS GRANTED: 0
    LANE: l0025
    WRITE: ~/Work/Kitty/ — the repo at HEAD 86f53cd (tree hash pinned in script 0), plus:
           tests/replays/ (new), tests/m2/ (new), tests/aros/run_m2.aros (new), the M2 additions
           to tests/t-sim.cpp, tests/t-snapshot.cpp, tests/t-input.cpp, tests/t-level.cpp,
           tools/kitty-hash.cpp's `--name` option (D99 only; its existing output unchanged), the
           Makefile's new `aros-m2` and `replays` targets, and tests/aros/lane_run.sh per D103.
           src/ is NOT edited in M2 ("M1 on AROS unchanged"). If a limit test (D98) exposes a
           defect in src/, stop that item, mark it FAIL, and report the gate line; the owner
           decides the fix. README.md and LICENSE are never edited.
           Every file this round writes outside the list above goes under build/m2/ (D50, D53).
           build/m0a*/, build/m0b*/ (earlier evidence) are never edited or deleted.
    DO NOT EDIT: ~/Work/Kitty/Docs/ (all of it — reports go in build/m2/, never in Docs),
           ~/Work/Kitty/AGENTS.md, ~/Work/Kitty/llm-wiki/ (D79), every ~/Work/host_lavapipe*/ directory.
    BUILDS: host g++ through the repo Makefile; the AROS cross-build through the repo Makefile with
           the toolchain taken from the environment only (AROS_CXX / AROS_CC / AROS_SYSROOT /
           AROS_SDK_INCLUDE). Vulkan4Aros v1 toolchain and SDK used read-only. No Vulkan4Aros
           build script, no library rebuild, no SDK symlink created by this round.
    RUN: the repo's binaries and tests; the acceptance gates below exactly as specified; read-only
           shell commands. No host window is opened in M2.
    LANES / BOOTS: a boot is any start of an AROS guest. Boots are allowed only while the number of
           lines in build/m2/boots.txt is below BOOTS GRANTED, only on the lane named in LANE, only
           through tests/aros/lane_run.sh and that lane's own launcher, and only after every M2a
           gate is PASS. Append one line `<ISO time> <lane> <reason>` to boots.txt BEFORE each
           launch attempt.
    LEDGER: build/m2/boots.txt is append-only (as M0b.23). With BOOTS GRANTED: 0 nothing may start a
           guest, write to ~/Work/lanes/, or submit a job to a spike server; the only exceptions are
           the runner's --check-transport and --dry-boot modes, which start no guest.
           Never `Avail FLUSH`, never RemLibrary, never reload a library. Any process this round
           starts is stopped before the final report. Never stop, kill or signal a process this
           round did not start.
    VULKAN4AROS REPO: READ-ONLY (cat/grep/ls/sed -n/git show/git log/git status, running its
           compilers, scripts/sfs_nav.py and the spike client). Never write a file in it; every path
           handed to the spike client is absolute and under build/m2/. Never run a write or
           destructive git command in it; never touch `src/abi/v1/AROS*`.
    OPENCODE BUILD TREE: ~/Work/Opencode/ is READ-ONLY (its crosstools may be run, never modified).
    GIT: read-only git commands in ~/Work/Kitty: status, log, show, diff, rev-parse, ls-files. No
           commit, reset, checkout, restore, switch, branch, stash, tag, merge, rebase, push, or any
           other command that moves HEAD, the index or a ref, in any repository, for any reason
           (D96). The owner commits M2 after review.
    PACKAGES: install nothing. WEB: read-only research allowed; post nothing, download no binaries.

Don't ask for, infer, widen or grant any authorization yourself. If the work seems to need
something outside this block, stop that item, mark it FAIL or BLOCKED, and list it in the final report.

## What this task is

M2 is "M1 on AROS unchanged" (engine design rev 5 §12): the deterministic core that M1 built on
Linux (`sim/`, `snapshot/`, `input/`, `level/`) must produce **identical state hashes on the AROS
guest** (H7 hash equality, C27) and the replay suite must pass **on both platforms** (H2). No new
features, no design edits, no renames, no change under `src/`.

M2 runs in two phases:

- **M2a (this dispatch, 0 boots).** Build the evidence the guest will be checked against: the
  replay corpus with Linux hashes, the limit and rewind tests the new testing rule requires (D98),
  the hash-line format (D99), the AROS build of the M2 harness (D101), and the runner mode that
  will run it on the guest (D103), proven with `--dry-boot`.
- **M2b (a later dispatch of this same file, after the owner raises BOOTS GRANTED).** Boot the
  lane, run the harness on the guest, fetch the hash lines, and compare (H7, H2-AROS).

**Why the testing rule is new.** The M1 review (fix commit `160a89f`) found five defects that
passed every M1 gate, because the tests stopped just short of the limits: the snapshot tests ran
500 ticks against a 512-tick input log, so the full-log path never ran; no test rewound twice; and
every room's permit door had exactly one permit. Rewind broke after ten seconds of play. M2 is the
milestone that proves the core on a second platform, so the core's limits must be exercised before
they are compared.

**How to report: gate lines and files, no explanations.** For each FAIL, give the gate line as
printed and stop. Don't write why it failed, don't call it expected, and **append nothing to a
gate line**. Census counts and the FAIL list are copied from `build/m2/census.txt`, never retyped.
**"Verbatim" means copied bytes.** **Copy numbers and hashes from command output; never type
them.** No "key result" paragraph, no summary of earlier rounds.

Standing rules carried from M0b.23, with `build/m0b23` read as `build/m2` and this file read as
the prompt: D35 (outdir under the round's build dir), D41 (ledger check), D46 as amended by D94 and
D95 (append-only census with `census.chain`; every script runs detached with its output in
`build/m2/logs/<name>.out`, started once per pass), D50 and D53 (writes under the round dir), D55
(never restore from a copy), D58 (one exec per guest command), D65 (three dead runs stop the
ladder), D75 (listing last), D79 (no wiki edits), D96 (stop if script 0 fails; git read-only), D97
(`RUNNER_EXIT=` on the launch line). C23 holds everywhere: **a check that cannot fail is not a
check** — every gate ships with a planted known-bad that makes it FAIL.

## Verified facts (measured 2026-12-09 — don't re-derive, don't contradict)

| Fact | Measured |
|---|---|
| Repo | `~/Work/Kitty` (no `repo/` subdirectory), `main` at `86f53cd`, pushed, tree clean. The M1 review fixes are `160a89f`. |
| Host gates at HEAD | `make test` all rc=0 (t-sim 70 checks); `make test-ubsan` rc=0; `kitty-lint src` rc=0; `make linux` and `make linux-debug` rc=0; `tests/rooms/check.sh` prints `CENSUS rooms pass=41 fails=0 blocked=0`; `make m1-crosscheck` prints `CROSSCHECK fails=0 blocked=0`. |
| World layout | `World` is 10296 B and `ForkRec` 1000 B (static_asserts in `src/include/sim_types.h`); `RoomBin` is 4036 B with `seed` at offset 24 and `grid` at 52 (static_asserts, since `160a89f`). |
| Capacity limits (from `sim_types.h`) | `SIM_LOG_TICKS` 512, `RING_KEYFRAMES` 19, `KEYFRAME_PERIOD` 25, `REWIND_TICKS` 450, `FORK_TICKS` 500, `MAX_CLONES` 16, `MAX_ENTITIES` 64, `MAX_GATES` 8, `MAX_WINDOWS` 8, `MAX_REQUESTERS` 8, `MAX_PADS` 32, `SIM_RECORDS` 64, `STARVE_MAX` 2500, `GRID_W`×`GRID_H` 128×128, `PIE_HOLD_TICKS` 25; the platform `EventSink` ring holds 64 events (`src/include/platform.h`). |
| AROS toolchain on this host | `/home/miller/Work/Opencode/build/sdk/tools/crosstools`: `x86_64-aros-gcc`/`g++` 10.5.0 with `collect-aros`. Sysroot `~/Work/projects/Vulkan4Aros/src/abi/v1/AROS/bin/pc-x86_64/AROS/Developer`. `aros_build_env.sh`'s v1 path `src/abi/v1/toolchain-core-x86_64` does not exist; export the variables explicitly. |
| Full `make aros` | Needs `AROS_SDK_INCLUDE` to realpath-equal `$(VK4A)/src/abi/v1/sdk/Developer/include` (`aros-precheck`). That symlink set is lane/owner provisioning; this round never creates it. Without it, `make aros` is BLOCKED, not worked around. |
| M1 cross-check | The four M1 modules compile with 0 warnings under the M0b flag set plus `-fwrapv`, link, and pass the ELF gate (REL / OS/ABI AROS / ABI Version 1 / 0 UND GLOBAL) with r12=0 in our objects; the 3 r12 sites in a linked binary are SDK dos-glue (`CallHook`, `DupFH`, `___showerror`). |
| Runner | `tests/aros/lane_run.sh` (452 lines) is M0b.23's: it reads BOOTS GRANTED and LANE from `$HOME/Work/Kitty/Docs/Development/dispatch/m0b23_aros_guest_opencode_prompt.md` (line 169) and confines output to `build/m0b23/`. |
| Vulkan4AROS audit | `scripts/aros_audit.sh` reads `4 error(s), 0 warning(s)` once the host ICD is built; the 4 errors are pre-existing environment gaps (AUXF_DEVICE and alertextra checks against the AROS tree's revision; no provisioned toolchain in that repo). None touches the engine's loader path. |
| kitty-hash | `kitty-hash room.bin logfile [--verbs] [--check HASH]`: loads a RoomBin, replays the log through `lv_replay`, prints `hash=%016llx ticks=… win=… lose=… room=…`; `--check` adds `kitty-hash: MATCH` or `kitty-hash: MISMATCH want=… got=…`. |
| AGENTS.md vs design | AGENTS.md: Fork/Join "Build it at M2 with determinism guarantees". Engine design rev 5 §12: M2 is "M1 on AROS unchanged". Not reconciled. |

## Design deltas (D98–D104 are new — implement exactly; list them in the report)

**D98 — the testing rule (limits and rewind-then-continue).** For every stateful module M2
exercises (`sim/`, `snapshot/`, `input/`, `level/`), add tests that cross each capacity limit, and
at least one rewind-then-continue sequence. Concretely, at minimum:

- **At, and one past, each limit.** For each limit in the facts table that the module owns:
  one case exactly at the limit and one case one past it, each asserting the documented behaviour
  (roll-off, clamp, refusal or cap). Required cases include: an input log of exactly 512 and of
  700 ticks with a rewind into the rolled window; a rewind past the 19-keyframe window (clamp); a
  fork recording of exactly 500 and of 501 ticks; all 16 clone slots live, then a 17th spawn; 64
  entities; 8 gates of each kind; a semaphore with `n=3` passed three times and refused the
  fourth; FORBID held to `STARVE_MAX` and to `STARVE_MAX + 1`; the 64-event `EventSink` full and
  one over; a wall set at x=127 and y=127 and refused at 128.
- **Rewind then continue, twice.** Play N ticks, rewind, play a *different* future, rewind again
  into the new future, and assert the hash equals a fresh replay of the new timeline. One case
  must rewind across the log roll-off boundary.
- **Every new case names its limit** in its check text, and **every case has a known-bad**: a
  plant (an off-by-one constant, a skipped truncation, a flipped log bit) that makes it FAIL. The
  plants live in a copy under `build/m2/plant/`, never in the tree; S-limits.canfail proves each.
- A limit test that fails on the current `src/` is a finding, not a test to weaken: stop the item,
  keep the test, mark the gate FAIL, report the gate line.

**D99 — one hash-line format on both platforms.** Every M2 harness (the four t-* binaries and
kitty-hash) prints, for each deterministic case, exactly one line
`HASH <suite>.<case> <16 lowercase hex>` with the FNV-1a of the final `World`, in a fixed case
order. kitty-hash keeps its `hash=… ticks=… win=… lose=… room=…` line and gains one option,
`--name <case>`, which adds the `HASH replay.<case> <hex>` line. H7 compares the two platforms'
sorted `HASH` sets byte for byte; a case present on one side
only is a FAIL, never skipped.

**D100 — the replay corpus.** `tests/replays/` holds, per greybox room, the solver's log
(`<room>.krpl`) and its Linux hash (`<room>.hash`), both written by a committed generator script
(`tests/m2/gen_replays.sh`), never by hand. Add at least: one log longer than `SIM_LOG_TICKS`, one
log that commits every verb the rooms use, and the three design known-bads for H2 — a log with one
flipped bit, a log replayed against a different `SEED`, and (as a t-level case) uninitialised
padding reaching the hash. `make replays` regenerates; a second run must leave every file
byte-identical (S-replays.stable).

**D101 — the AROS M2 harness build.** A Makefile target `aros-m2` builds `kitty-hash` and
`t-sim`, `t-snapshot`, `t-input`, `t-level` for AROS into `build/aros-m2/`, compiling the four
modules with exactly the flags `make aros` uses for them (`$(AROS_CXX_FLAGS) $(INC_SIM) -fwrapv`),
and runs the existing `aros-gate` checks (REL, OS/ABI AROS, ABI Version 1, 0 UND GLOBAL, r12=0 in
our objects) on each binary. `aros-m2` depends on `aros-precheck`; if the SDK is not provisioned
it stops BLOCKED. Not part of `all`/`linux`/`tests`/`test`.

**D102 — pin stamp.** Each platform's hash file starts with one stamp line:
`STAMP head=<git rev-parse HEAD> tree=<script 0 tree hash> cxx=<AROS_CXX or g++ --version, first line> aros_pin=<AROS_PIN as read from its file>`.
Values are copied from command output. H7 requires `head` and `tree` to match across platforms.

**D103 — the M2 runner.** `tests/aros/lane_run.sh` changes only in: the round name (`m0b23` →
`m2`, paths and messages), the prompt path it reads the grant from (this file), the package it
deploys (`build/aros-m2/` binaries, `tests/replays/`, `run_m2.aros`), and one new step after the
probe: `Execute RAM:kitty/run_m2.aros`, which runs each harness binary as its own exec (D58),
writing `out/hash_<binary>.txt` and `out/rc_<binary>.txt`. Every other step, refusal and exit code
is unchanged. `--dry-boot` with stubs must walk the whole new step.

**D104 — BLOCKED is a state.** In M2a every guest gate prints `GATE <name> BLOCKED no boots
granted` and counts as blocked, never pass. A gate that did not run prints BLOCKED, never FAIL.

## Work items (M2a)

1. **W1 — limit and rewind tests (D98)** in `tests/t-*.cpp`, each printing D99 hash lines.
2. **W2 — replay corpus (D100)** with `tests/m2/gen_replays.sh` and `make replays`.
3. **W3 — AROS harness build (D101)**, gated; BLOCKED if the SDK is not provisioned.
4. **W4 — runner (D103)** and `tests/aros/run_m2.aros`; `--dry-boot` and `--check-transport`.
5. **W5 — the H7 comparer** `tests/m2/h7_compare.sh <linux_hashes> <aros_hashes>`: sorts both
   `HASH` sets, checks the stamps (D102), prints `GATE H7.<case> PASS|FAIL` per case and
   `CENSUS h7 pass=<n> fails=<n> blocked=<n>`. In M2a it is proven against two Linux runs (PASS)
   and against a planted one-line difference (FAIL).
6. **W6 — the report** `build/m2/report.md`, in the sections listed under "Report".

## Acceptance gates (each output in `build/m2/logs/<name>.out`, D95)

| Gate | Command | PASS when | Known-bad that must FAIL it |
|---|---|---|---|
| S0.pin | script 0 | HEAD `86f53cd`, tree hash recorded, tree clean before work | — (stops the round on FAIL, D96) |
| S-host | `make test`, `make test-ubsan`, `kitty-lint src`, `make linux linux-debug` | all rc=0 | planted lint hit in a copy |
| S-rooms | `tests/rooms/check.sh` | `fails=0 blocked=0` | (its own known-bads) |
| S-limits | the D98 cases inside `make test` | every new check passes; each limit has an at and a past case | S-limits.canfail: each plant in `build/m2/plant/` makes its case FAIL |
| S-rewind2 | the rewind-then-continue cases | hash equals the fresh replay | a plant that skips truncation |
| S-replays | `make replays && kitty-hash … --check` per room | every room's hash matches; corpus byte-stable on rerun | flipped bit; wrong SEED; padding |
| S-cross | `make m1-crosscheck` | `CROSSCHECK fails=0 blocked=0` | (proven in M1) |
| S-aros-m2 | `make aros-m2` | every binary passes the ELF and r12 gates | BLOCKED if the SDK is not provisioned (D104) |
| S-runner | `lane_run.sh --check-transport` and `--dry-boot` | walks every step incl. D103's, exits 0, starts no guest | a stub that drops `hash_t-sim.txt` |
| S-h7.self | `h7_compare.sh` on two Linux runs | all PASS | a one-line planted difference |
| H7 (M2b) | guest run + `h7_compare.sh` | every case PASS, stamps match | BLOCKED in M2a (D104) |
| H2-AROS (M2b) | guest `kitty-hash --check` per room | all PASS; the flipped-bit log FAILs on the guest too | BLOCKED in M2a (D104) |

## Report (`build/m2/report.md`)

1. Census counts, copied from `census.txt`.
2. FAIL and BLOCKED gate lines, copied, nothing appended.
3. Each D98 case: the limit it names, its check text, its plant, and the S-limits.canfail line.
4. Deltas D98–D104 as implemented, one line each with file paths.
5. Files written outside `build/m2/`, from `git status --porcelain`.
6. Departures from this prompt: each one, or "none" — checked against the chain, not memory.

## Stop conditions

Stop the round and report when: script 0 fails (D96); any step would need something outside the
authorization block; a limit test exposes a defect in `src/` (report it; don't fix it in M2a); or
`aros-precheck` reports a stale SDK (mark S-aros-m2 BLOCKED and carry on with the rest).

## Owner decisions before M2b (not opencode's)

- BOOTS GRANTED for M2b, after reviewing M2a.
- Provisioning the `src/abi/v1/sdk/Developer/include` symlink set the `aros-precheck` compares.
- Which AROS compiler the H7 binaries use: `make aros`'s lane toolchain, or the gcc 10.5.0
  crosstools that `m1-crosscheck` uses. D102 records it either way.
- AGENTS.md puts Fork/Join at M2 "with determinism guarantees"; the engine design puts M2 at "M1
  on AROS unchanged". This prompt follows the design; the session-level fork wiring is not in
  scope until the owner reconciles the two.
- The M1 human gate (three unassisted players) has not run.
