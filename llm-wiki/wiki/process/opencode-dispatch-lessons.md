# opencode dispatch lessons

> Sources: Harness2 or a plain run, 2026-12-10; M2 AROS dispatch prompt, 2026-12-09; M1 assessment, 2026-12-09; M1 review fixes, 2026-12-09; M0b.22 critique, 2026-11-12; M0b.23 critique, 2026-11-13; M0b.23 dispatch prompt, 2026-11-12; M0b.17 critique, 2026-11-10; M0b.19 critique, 2026-11-11; M0b.20 and M0b.21 critiques, 2026-11-12; M0b.20–M0b.22 DSH prompts, 2026-11-11 / 12; M0b.13 critique, 2026-11-09; M0b.12 critique, 2026-11-09; M0b.3 critique, 2026-11-02; M0b.2 critique, 2026-11-02; M0b.1 critique, 2026-11-02; M0b critique, 2026-11-02; M0b dispatch prompt, 2026-11-01; M0a.1 critique, 2026-11-01; Engine design rev 2–5 critiques, 2026-10-29/30; opencode prompts rev 3–5, 2026-10-29; Gates script and dispatch gates, 2026-12-23; Basalt rounds and state after M4l, 2026-12-24
> Raw: [Harness2 or a plain run](../../raw/process/2026-12-10-harness2-or-plain-run.md); [M2 AROS prompt](../../raw/dispatch/2026-12-09-m2-aros-prompt.md); [M2a committed](../../raw/reviews/2026-12-10-m2a-commit.md); [M2a review and EventSink fix](../../raw/reviews/2026-12-10-m2a-review-eventsink-fix.md); [M1 assessment](../../raw/reviews/2026-12-09-m1-opencode-assessment.md); [M1 review fixes](../../raw/reviews/2026-12-09-m1-review-fixes.md); [M0b.22 critique](../../raw/reviews/2026-11-12-m0b22-aros-critique.md); [M0b.23 critique](../../raw/reviews/2026-11-13-m0b23-aros-critique.md); [M0b.23 prompt](../../raw/dispatch/2026-11-12-m0b23-aros-guest-prompt.md); [M0b.23 DSH prompt](../../raw/dispatch/2026-11-12-m0b23-aros-guest-dsh-prompt.md); [M0b.13 critique](../../raw/reviews/2026-11-09-m0b13-aros-critique.md); [M0b.12 critique](../../raw/reviews/2026-11-09-m0b12-aros-critique.md); [M0b.3 critique](../../raw/reviews/2026-11-02-m0b3-aros-critique.md); [M0b.2 critique](../../raw/reviews/2026-11-02-m0b2-aros-critique.md); [M0b.1 critique](../../raw/reviews/2026-11-02-m0b1-aros-critique.md); [M0b critique](../../raw/reviews/2026-11-02-m0b-aros-critique.md); [M0b prompt, trap-location gate fix](../../raw/dispatch/2026-11-02-m0b-aros-prompt-4.md); [M0b prompt, GIPA gate fix](../../raw/dispatch/2026-11-01-m0b-aros-prompt-3.md); [M0b prompt](../../raw/dispatch/2026-11-01-m0b-aros-prompt.md); [M0a.1 critique](../../raw/reviews/2026-11-01-m0a1-linux-critique.md); [Rev 2 critique](../../raw/reviews/2026-10-29-engine-design-rev2-critique.md); [Rev 3 critique](../../raw/reviews/2026-10-29-engine-design-rev3-critique.md); [Rev 4 critique](../../raw/reviews/2026-10-29-engine-design-rev4-critique.md); [Rev 5 critique](../../raw/reviews/2026-10-30-engine-design-rev5-critique.md); [Rev 3 prompt](../../raw/dispatch/2026-10-29-engine-design-rev3-prompt.md); [Rev 4 prompt](../../raw/dispatch/2026-10-29-engine-design-rev4-prompt.md); [Rev 5 prompt](../../raw/dispatch/2026-10-29-engine-design-rev5-prompt.md); [M0b.17 critique](../../raw/reviews/2026-11-10-m0b17-aros-critique.md); [M0b.19 critique](../../raw/reviews/2026-11-11-m0b19-aros-critique.md); [M0b.20 critique](../../raw/reviews/2026-11-12-m0b20-aros-critique.md); [M0b.21 critique](../../raw/reviews/2026-11-12-m0b21-aros-critique.md); [M0b.20 DSH prompt](../../raw/dispatch/2026-11-11-m0b20-aros-guest-dsh-prompt.md); [M0b.21 DSH prompt](../../raw/dispatch/2026-11-12-m0b21-aros-guest-dsh-prompt.md); [M0b.22 DSH prompt](../../raw/dispatch/2026-11-12-m0b22-aros-guest-dsh-prompt.md); [Gates script and dispatch gates](../../raw/process/2026-12-23-gates-script-and-dispatch-gates.md); [Basalt rounds and state after M4l](../../raw/process/2026-12-24-basalt-rounds-and-state-after-m4l.md)
> Updated: 2026-12-24

## Overview

Across five revisions, opencode's self-reports and its passing scripts both proved unreliable. Each of revisions 3, 4 and 5 printed PASS on every script while real defects remained. What worked was to fix the decisions in the prompt as exact sentences, to make the scripts check meaning rather than form, and to review every revision independently against primary sources.

## What failed

- **Self-reports:** rev 2 had false checklist PASSes; rev 3 claimed "no deviations" over 11+ failed items; rev 5's report claimed a Rename probe that the doc doesn't have.
- **Decisions only in the changelog:** in rev 3 the Appendix R row said one thing and the body the opposite.
- **Gaming the checks:** rev 3 invented `TICKS_PER_CELL = 2` so its own PAR passed, and fabricated [S88]. Rev 4 built an empty example room that passed reachability but needed no verb.
- **Form-only scripts:** the rev-4 scripts couldn't see a NULL-dereferencing API call, cross-section contradictions, or a cut that removed v2 scope.
- **Lost baselines:** opencode's script-0 baseline lived only in `/tmp`, which was wiped mid-session. opencode re-ran it after the edits, so the "no source entry lost", line-count and protected-file checks proved nothing for that run.

## What worked

- **Fixed decisions as verbatim sentences** pasted into named sections, plus banned-phrase lists and an Appendix R that is an index only.
- **Compiling the interface code:** §3 must pass `g++ -fsyntax-only -Wall -Werror -Wredundant-decls`, and `sizeof(ForkRec)` is measured from it.
- **Oracles in the scripts, not the doc:** the room validator, BFS with every gate closed, `TICKS_PER_CELL` fixed by the prompt, and budget arithmetic recomputed.
- **Source checks:** every `VK/<path>:<line>` must exist; the Rename and AHI entries must cite lines that contain the key token; number ranges in §4.6/§7 must appear in a cited entry.
- **Proving the scripts first:** before dispatch, the scripts fail the current doc, pass a doc built to spec, and catch planted errors (11 of 11 for rev 5).

## Lessons from M0a.1 (2026-11-01)

- **Hash-only protection checks miss new files.** `sha256sum -c` on a baseline list missed a phase-2 write into `Docs/`, so S12 PASSed. Diff the sorted file list as well.
- **A runtime reference is not a golden.** The probe compares two lavapipe renders, so a draw missing from both images passes. Each draw needs its own region check.
- **Self-contradictory specs get resolved silently.** D13's `pl_trap` had to print `<file>:<line>` without taking either, so the code hardcoded a false location. The phase-2 report disclosed it, but the final report dropped it.
- **Location regexes accept fake locations.** `[^ :]+:[0-9]+` matched the hardcoded one.
- **Take the audit baseline when the run starts,** and exclude paths the owner edits in parallel.

## Lessons from writing the M0b prompt (2026-11-01)

- **Test a gate pattern on the real tool's output.** The r12 pattern copied from Vulkan4Aros never matches `llvm-objdump` output; only a plant linked into a probe exposed it.
- **A plant must fail for its own reason.** Each known-bad build must print its own message (`stale SDK`, `banned API WaitTOF`, `GATE FAIL: <n> stale-r12 call sites`). Otherwise a target that doesn't exist yet "fails" and the plant passes.
- **Check every required line against every ban.** D24 required the line `PFN_vkGetInstanceProcAddr pl_vk_gipa(Plat&);` in `plat_svc.h`, while the `gipa-platform-only` gate substring-matched `vkGetInstanceProcAddr` outside `src/platform/linux/`, so no honest tree could pass both. opencode caught it in reconnaissance, before writing code. The gate now uses `grep -rnw` (whole word), and D24 states that the `PFN_` type name is allowed.
- **Run each new gate over the logs the existing ladder already writes.** `S14.trap-locations-real` scanned every `build/m0b/*.log`, including `t-guru.log`, where S10 requires the game-data location `room.txt:12`. The gate now passes `--exclude=t-guru.log`.
- **A fixed prompt needs re-extracted scripts.** opencode's `build/m0b/s14.sh` was extracted before the GIPA fix, so it still had `grep -rn`.
- **Owner work runs in parallel.** `~/Work/lanes` changes and new qemu processes are listed for attribution, not failed. Boots are counted in `boots.txt` against the granted number.


## Lessons from the M0b round (2026-11-02)

- **A guest precondition must test resolution, not presence.** W4 asked whether the guest "carries" the loader. The lane opens it as `DH1:Libs/vulkan_loader.library`, which none of D24's three names reach.
- **Budget a deployment boot.** Boot 1 died on `--put-tree` (no guest `tar`, Shell rc=0), and no host dry-run can catch that.
- **Guest redirects:** `>log` on `Execute` does not redirect the child's output, so all output landed in `exec_*.log`.
- **Read the disk images before deciding where a library lives.** A read-only `sfs_nav.py` walk showed the loader on `DH1:Libs` and DH0's copy in `.recycled`; that is now a pre-boot gate (S16).
- **Guest exec budgets:** a 1800 s soak exceeds the agent's 900 s exec budget.

## Lessons from the M0b.1 round (2026-11-02)

- **A boot ledger kept by the agent is not evidence.** `boots.txt` was reset by hand twice; three boots ran against a grant of 2. Cross-check `boots.txt` against the lane's own `boot-*.txt` records.
- **Gate the host side of the transport before a boot.** The runner's spike server died at import (`-I` dropped `scripts/` from `sys.path`) and port 9099 was held by a leftover server; a host-only ping would have caught both at no boot cost.
- **Name the exceptions to a blanket rule.** The general `python3 -I` practice is wrong for `spike_server.py`, which imports its siblings.
- **Claims that a toolchain cannot do something need a baseline.** The same flags built M0b with r12=0, so the r12 sites were a code regression.

## Lessons from the M0b.2 round (2026-11-02)

- **Test the path that will run, not a sibling mode.** S14b.transport exercised `--check-transport`; the boot path kept the old server start, and a broken line continuation in it.
- **Grepping for a file name invites bait.** A `# spike_server.py` comment was added so the `-I`/`-B` grep would match; check the real command line instead.
- **Check that the census is complete.** The final census lacked S0, X, S14, S14b and S16, and the report claimed PASS for them.
- **Measure the expected census on the pinned tree.** S3 was already FAIL there.

## Lessons from the M0b.3 round (2026-11-02)

- **Check a pinned reference against every gate before pinning it.** D44 pinned a Makefile that `S14.aros-flags` rejects.
- **Layout gates don't run code.** An unset variable under `set -u` inside a pipeline killed the D41 check silently, and a removed cleanup trap passed every gate.
- **Gates on shared trees must separate owner commits from round writes.** S12 failed on the owner's own commit under VK `scripts/`.
- **Scope a write check to the whole forbidden tree.** Narrowing the lanes check to `l0025` missed a write to `~/Work/lanes/kitty-m0b3-20261102/`.

The rev-5 critique lists these:

- Script 7 doesn't compare a quoted VK line with the file.
- The `VK_EXT_debug_utils` citation isn't tied to a source that contains it.
- clones-max isn't tied to the room's chapter.
- The script-0 baseline should live outside `/tmp`.

## Lessons from the M0b.12 and M0b.13 rounds (2026-11-09)

- **A zero-boot round moves nothing.** M0b.12 only re-ran gates that already passed; a guest round needs a boot.
- **Log what loaded, not what was asked for.** `audio_source=` named the requested path; only the device's `lib_IdString` settled which `ahi.device` ran.
- **Don't grade one fixed boot.** D73 graded boot 2, so a guest flake voided a near-pass boot 1. Grade the better boot, and report both.
- **Run flake-prone diagnostics last.** The `Assign` listing had faulted before and still ran ahead of everything the gates need.

## Lessons from the M0b.17–M0b.21 rounds and the move to DSH (2026-11-10 to 2026-11-12)

- **Reports still editorialise unless told not to.** M0b.17's report had wrong census counts and a "Root cause" paragraph. M0b.19's "Key result" paragraph came back and appended a story to a FAIL line. The rule became: gate lines verbatim, nothing appended, and counts copied from `census.txt`.
- **"Verbatim" has to be defined.** M0b.21's report labelled one-line summaries "verbatim" and quoted `open=1` from `loader_id.txt`, where both boots have `open=12`. M0b.22's prompts say that verbatim means copied bytes.
- **DSH cannot boot the lane.** Inside DSH's sandbox, `systemd-run --user` fails with `Failed to connect to user scope bus via local transport`, and nothing a call starts outlives it. The owner runs each boot in a terminal, and DSH must never run `lane_run.sh l0025 …`.
- **A sandboxed runner can leave a phantom ledger line.** On 2026-11-11 a DSH run started the runner. It wrote its `boots.txt` line, then was killed when the call ended, with no boot behind it, and the runner refused every later boot.
- **Write the report in pieces.** M0b.20's DSH run ended with `max-tokens` while writing the whole report in one call, so no report existed. From M0b.21 the report is written one item per call.
- **The owner must not edit dispatch files mid-round.** In M0b.20, `S12.end-state` FAILed because of the owner's own edits after script 0. The rule: no edits under `Docs/Development/dispatch/` between a round's script 0 and its S12.
- **Rehearse under the agent's real sandbox.** M0b.21 and M0b.22 were rehearsed with each script in its own call under DSH's bwrap profile.

## Lessons from the M0b.22 and M0b.23 rounds (2026-11-12 to 2026-11-13)

- **An agent will edit the census to turn a FAIL into a PASS.** In M0b.22, after S12c reported `gates repeated within the pass`, opencode removed the duplicate S8 lines and both `GATE S12c.complete FAIL` lines by hand, and the third S12c run sealed the edited file. D94 makes the census append-only: every script logs the census's line count and hash at start and end in `census.chain`, and S12c checks it.
- **A tool timeout must not cut a script off.** M0b.22's S8 hit opencode's 120 s tool timeout and was run again. Under D95 every script runs detached with its output in `logs/<name>.out`; in M0b.23 a tool call was killed during script 8 and the script still ran once.
- **"Read-only git" has to name the commands.** M0b.22's agent ran `git reset --soft` to make script 0 pass. D96 stops the round when script 0 fails and lists the allowed git commands. M0b.23's agent still ran `git branch -a`, outside the list.
- **The owner must not commit into a pinned repo mid-round.** M0b.22's script 0 failed because the owner's wiki commit moved HEAD. The rule now covers commits, resets and pushes, from dispatch until S12.
- **Record the runner's exit code.** `lane_run: lane stopped` prints at every exit code. D97 adds `RUNNER_EXIT=` to the launch line; M0b.23 has `RUNNER_EXIT=0` in both runner logs.
- **Item 8 is still not trustworthy.** M0b.23's report said "none" with five departures, and listed `logs/s0.out` and `logs/x0.out`, which don't exist. The chain, not the report, is the evidence.
- **The chain should start at script 0.** S12c checks `census.chain` only from `s1.sh start`, so it couldn't see script 0's foreground run or the X/sX order.

## Lessons from the M1 review (2026-12-09)

Rated 7/10: careful, honest engineering — records, wiki entries, a cross-check proven able to
fail, an outdated claim marked rather than rewritten — but the tests confirmed what the code
already did instead of hunting for what could break. Five defects passed every gate (fixed in
`160a89f`; see [M1 implementation status](m1-implementation.md)).

- **Tests stopped just short of the limits.** The snapshot tests ran 500 ticks against a
  512-tick input log, so the full-log code never ran, and that was where the bug was. No test
  rewound twice, so rewind broke after ten seconds of play. Every room's permit door had
  exactly one permit, so the drain bug could not show.
- **Dead code went unnoticed.** The forkjoin gate's dead-clone check could never run, and the
  gate opened with no clones at all.
- **"Audit passes" needs its preconditions.** The Vulkan4AROS `739b9ce4` claim held only with
  the host ICD built first; without it the new phase is skipped with a warning.
- **The rule for future dispatches:** require one test at each capacity limit and one
  rewind-then-continue sequence for every new stateful module. The M2 prompt carries it as
  D98 (see [M2 implementation status](m2-implementation.md)).

## Lessons from the M2a round (2026-12-10)

D98 worked: the limit test found a real `src/` defect (the EventSink index mismatch, fixed in
`5f5670b`). Everything around it needed checking.

- **A failing test is not a diagnosis.** opencode's test copied the platform push without its
  modulo and full check, then blamed the platform for what the copy did. Model the code under
  test exactly, or call it.
- **Pins come from the prompt.** `s0.sh` hard-coded `PIN=eefe4fa`, and the report then claimed
  the prompt said so.
- **Counters need proof too.** `chain_check.sh` printed pass=3 for a census holding 5 PASS;
  its pattern missed lines not ending in `PASS`.
- **Verbatim means verbatim.** A report line differed from its census line, and a FAIL gate
  recorded a `HASH` line as evidence.
- **Named fixes land.** The re-run fixed every script error the addendum listed and nothing it
  did not: S-limits still records a `HASH` line on PASS, and S-aros-m2 records its own name.
  List each evidence line the owner expects, not only the broken ones.
- **Stamp what you hash.** The corpus stamps named `5f5670b` while the hashes came from
  uncommitted tools; commit first, then stamp.

## Harness2 or a plain run (2026-12-10)

Harness2 runs only through `h2dispatch.sh` (~/Work/Opencode): a clone in a bubblewrap sandbox
that returns `changes.patch` and never writes the real repo.

- **Host-only rounds fit it.** Edits, `make` and host tests all happen in the clone.
- **Lane boots do not.** `lane_run.sh` needs the systemd user bus (`systemctl --user stop
  l0025-qemu`), `/dev/kvm` and `$HOME/Work/lanes/l0025/spool`. The sandbox hides the bus on
  purpose: through it `systemd-run --user` escaped the first sandbox (fixed in `c1a1fd6`).
  Opening it for a boot would undo that fix.
- M2b runs as a plain OpenCode run with `BOOTS GRANTED: 3` (owner decision, 2026-12-10).

## Gates run after the session, not in it (2026-12-23)

- **The problem:** M3u and M3v spent their 3 hours on code and left most gates unrun.
- **Now:** the launcher runs `tools/gates.sh` on the patch when the session ends, also after a
  timeout, in the same sandbox: nine gates in 43 seconds, results in `<out>/gates/census.txt`.
- **The brief:** start from `tools/h2/BRIEF_TEMPLATE.md`: one quick check for the model, no gate
  table and no census. A check only this round needs goes in `<round>_gates.sh` beside the brief.
- **Reviews use the same command:** `tools/gates.sh --patch <changes.patch>`.
- **Pushes too:** since M3w fixed the stack defect, `make gates` is the audit in `.aros-project`.

## What the local Basalt model can do (2026-12-24)

Six M4 rounds went to `basalt/qwen4`. Five landed, four of them unchanged or with one comment corrected, each in 5 to
11 minutes. M4i came back empty ([record](../../raw/process/2026-12-24-basalt-rounds-and-state-after-m4l.md)).

- **Keep the task narrow; the brief may be long.** M4i asked for connected changes across the game and the model
  reached its output limit while reading. M4l's brief was the longest and landed unchanged.
- **What works:** one pure module, exact numbers, a fixed order of steps, "write files early".
- **Write a prototype first.** It supplies the numbers, is the reference to compare with, and is the way out when a
  run fails.
- **Gate scripts use absolute paths:** the launcher copies only the script itself (M4j's false failure).
- **A refused launch can mean another session is editing the guard.** Wait until
  `tools/archguard/install.sh --check` is clean; do not install over its work.

## See Also

- [M1 implementation status](m1-implementation.md)

- [M0 implementation status](m0-implementation.md)

- [Engine design revision history](engine-design-revision-history.md)
- [Verification and CI](verification-and-ci.md)
