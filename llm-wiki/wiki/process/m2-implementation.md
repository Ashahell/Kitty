# M2 implementation status

> Sources: M2 AROS dispatch prompt, 2026-12-09; M2a review and EventSink fix, 2026-12-10; M2a committed, 2026-12-10; Lane l0025 gone and AROS updated, 2026-12-10; AROS 79f9976d5b built, 2026-12-10; 8dd6a85 pushed, 2026-12-10; Wiki branches pushed, 2026-12-10; Wiki branch pushed at 71e6c09, 2026-12-10; Wiki branch pushed at 7fd2dbf, 2026-12-10; Wiki branch pushed at 96526f9, 2026-12-10; Engine design rev 5, 2026-10-30; AGENTS.md, 2026-11-13; AROS kernel __cli fix, 2026-12-10; M2b third run, 2026-12-10; M2b fourth run and commit, 2026-12-10; main pushed at edf751b, 2026-12-10
> Raw: [M2 AROS prompt](../../raw/dispatch/2026-12-09-m2-aros-prompt.md); [M2a review and EventSink fix](../../raw/reviews/2026-12-10-m2a-review-eventsink-fix.md); [M2a committed](../../raw/reviews/2026-12-10-m2a-commit.md); [l0025 gone, AROS updated](../../raw/platform/2026-12-10-l0025-gone-aros-upstream-update.md); [AROS 79f9976d5b built](../../raw/platform/2026-12-10-aros-79f9976d5b-build-and-lane-cd.md); [8dd6a85 pushed](../../raw/process/2026-12-10-push-8dd6a85.md); [Wiki branches pushed](../../raw/process/2026-12-10-wiki-branches-pushed.md); [Wiki branch pushed at 71e6c09](../../raw/process/2026-12-10-wiki-branch-push-71e6c09.md); [Wiki branch pushed at 7fd2dbf](../../raw/process/2026-12-10-wiki-branch-push-7fd2dbf.md); [Wiki branch pushed at 96526f9](../../raw/process/2026-12-10-wiki-branch-push-96526f9.md); [Engine design rev 5](../../raw/engine-design/2026-10-30-engine-design-rev5.md); [AGENTS.md, 2026-11-13](../../raw/project/2026-11-13-agents-md.md); [AROS kernel __cli fix](../../raw/platform/2026-12-10-aros-kernel-cli-fix-lane-boots.md); [M2b third run](../../raw/reviews/2026-12-10-m2b-third-run.md); [M2b fourth run, committed](../../raw/reviews/2026-12-10-m2b-fourth-run-committed.md); [t-level skip fixed, edf751b](../../raw/process/2026-12-10-main-push-edf751b.md); [the Fork/Join decision](../../raw/project/2026-12-13-fork-join-decision.md)
> Updated: 2026-12-13

## Overview

M2 is "M1 on AROS unchanged" (engine design rev 5 §12): the deterministic core M1 built on Linux
must produce identical state hashes on the AROS guest (H7 hash equality, C27), and the replay
suite must pass on both platforms (H2). The prompt allows no new features and no change under
`src/`. It is written (2026-12-09) but not yet dispatched.

## The two phases

- **M2a (host only, `BOOTS GRANTED: 0`).** opencode builds the limit and rewind tests, the replay
  corpus with its Linux hashes, the AROS build of the harness (`make aros-m2`), the runner's new
  guest step, and the H7 comparer `tests/m2/h7_compare.sh`. Every guest gate prints
  `GATE <name> BLOCKED no boots granted` (D104).
- **M2b (the same file, dispatched again).** Starts only after the owner reviews M2a and raises
  `BOOTS GRANTED`: boot lane l0025, run the harness on the guest, fetch the hash lines, compare.

The prompt pins the repo at `86f53cd` (script 0's `S0.pin`); `Docs/` is ignored so the prompt
file does not dirty the tree.

> **Status: Outdated** (2026-12-10)
> Two owner commits landed while M2a ran, and the prompt was re-pinned to `bfb4b4f` and then
> `5f5670b`, with dated owner addenda (M2a review and EventSink fix, 2026-12-10).

## New deltas (D98–D104)

- **D98, the testing rule.** Every stateful module M2 exercises gets a case at each capacity limit
  and one past it, and at least one rewind-then-continue sequence that rewinds twice, once across
  the log roll-off boundary. Every case has a planted known-bad kept under `build/m2/plant/`. A
  limit test that fails on the current `src/` is reported, never weakened. This is the
  [M1 review lesson](opencode-dispatch-lessons.md) turned into a delta.
- **D99, one hash-line format:** `HASH <suite>.<case> <16 lowercase hex>` on both platforms;
  kitty-hash gains `--name <case>` for it. H7 compares the sorted sets byte for byte, and a case
  present on one side only is a FAIL.
- **D100, the replay corpus** in `tests/replays/`, written by `tests/m2/gen_replays.sh`, never by
  hand, with the design's three H2 known-bads (flipped bit, different `SEED`, uninitialised
  padding).
- **D101, `make aros-m2`:** kitty-hash and the four t-* binaries for AROS with the flags
  `make aros` uses for the sim modules, through the existing ELF and r12 gates; BLOCKED when the
  SDK is not provisioned.
- **D102, a pin stamp** on each platform's hash file (`head`, `tree`, `cxx`, `aros_pin`); H7
  requires `head` and `tree` to match.
- **D103, the M2 runner:** M0b.23's `lane_run.sh` with the round name, grant file and package
  changed, plus one `Execute RAM:kitty/run_m2.aros` step.
- **D104, BLOCKED is a state,** never PASS and never FAIL.

The M0b standing rules carry over with `build/m2` for `build/m0b23`: D35, D41, D46 as amended by
D94 and D95, D50, D53, D55, D58, D65, D75, D79, D96, D97.

## M2a round and review (2026-12-10)

opencode reported M2a complete; the review found its report partly wrong and one real `src/`
defect behind a wrong diagnosis.

- **`make aros` runs (`bfb4b4f`).** The SDK symlink is provisioned in Vulkan4AROS, the three
  `in_*` prototypes spell `struct Input&` (AROS `<proto/dos.h>` declares `Input()`), and the r12
  gate counts our objects only; the v1 SDK glue's 3 sites are reported and exempt. `make aros-m2`
  builds all five harness binaries. The compiler is the v1 gcc 10.5.0; there is no gcc-16 on the
  host, and gcc-16 is the v11 ABI. See [AROS platform facts](../platform/aros-platform-facts.md).
- **EventSink fixed (`5f5670b`).** The platforms wrapped the ring's `head` at 64 while `in_poll`
  let `tail` run free, so after the first wrap `in_poll` looped until `tail` wrapped the u32
  (a reproduction reported `consumed 4294967272`). opencode's diagnosis (an unmasked `head`
  writing past the struct) was wrong; its test modelled code the platforms don't have. Both
  platforms now push through `sink_push` in `platform.h`: free-running u32 indices, slot =
  index % 64, full at 64 unread events. `t-input checks=60 fails=0`.
- **Report errors to fix before re-running M2a:** `s0.sh` hard-coded `PIN=eefe4fa`; the census
  holds 5 PASS but `chain_check.sh` printed pass=3; the S-cross line was not copied verbatim;
  S-limits recorded a `HASH` line as its failure evidence.
- **Not fixed:** the host test objects have no header dependencies, so a stale test binary can
  hide a header change.

## M2a committed (2026-12-10)

The re-run at `5f5670b` fixed the round's own scripts (pin, PASS count, verbatim census, a failed
gate's `FAIL` line, a real EventSink plant) and reported `CENSUS chain ok gates=9 pass=9 fails=0 blocked=0`
with 13/13 can-fail proofs; the review reproduced every gate. The owner committed the round as
`7446904` (D98 tests, `kitty-hash --name`, `tests/replays/`, `make aros-m2`, the M2 runner step,
`h7_compare.sh`), then restamped the corpus at it as `dadf22d`: only the 14 STAMP lines changed,
every HASH identical. A stamp names the commit that produced it, never the commit that holds it.
At `dadf22d` all 14 replay hashes verify (`replay checks: 14 cases, 0 failures`).

The prompt now pins `dadf22d`. Owed before or during M2b: rebuild `build/m2/pkg` for every boot
(`lane_run.sh` reuses a package it finds) and record the binaries' sha256; evidence lines that
decide the verdict (S-limits records a `HASH` line, S-aros-m2 its own name); `h7_compare.sh`
scratch files under `build/m2/` instead of `/tmp`.

## M2b: first dispatch blocked; diskless lane (2026-12-10)

The first M2b run (`BOOTS GRANTED: 3`) closed the three pre-boot items and re-ran the M2a
gates (9 PASS), then stopped: `no launcher: …/scripts/lane_l0025_boot.sh`, census
`gates=11 pass=9 fails=0 blocked=2`, no boot spent. The launcher is on Vulkan4AROS master only,
and the lane's disks no longer exist. Owner decisions: no lane rebuild; a diskless Live-CD boot
(the harness needs only `RAM:` and the agent), built from upstream AROS `79f9976d5b`. Before the
re-dispatch `lane_run.sh` needs the diskless launcher, no M0b audio or DH1 steps, and its ledger
in `build/m2/boots.txt` (it writes `build/m0b23/boots.txt`). See
[AROS platform facts](../platform/aros-platform-facts.md).

AROS `79f9976d5b` built and the lane CD made (`lane_iso sha256=221c0fc2…`); Kitty's AROS
binaries build on it after owner commit `8dd6a85`, pushed to `origin/main` (`dadf22d..8dd6a85`). The wiki branches `wiki-m2a-commit` (Kitty) and `wiki-l0025-diskless` (Vulkan4AROS) are pushed, not merged (Kitty's last pushed at `96526f9`); Kitty's merges after M2b. The prompt now pins `8dd6a85` with a fifth
owner addendum, and OpenCode was re-dispatched on M2b (BOOTS GRANTED 3, none used).

## M2b: second run halted in the kickstart; 3 more boots (2026-12-10)

The second M2b run spent all 3 boots; each guest halted before any output, so H7 and H2-AROS stayed
BLOCKED (9 host gates PASS; report kept as `build/m2/report.run2.md`). The cause was AROS, not the
round: the kernel's undefined `__cli` stopped the kickstart load, and AROSTCP could not find its
modules. Both are fixed locally (see [AROS platform facts](../platform/aros-platform-facts.md));
lane CD `cfa57788…`. The owner granted 3 more boots (`BOOTS GRANTED: 6`, sixth addendum): the
runner must count only non-empty lane boot records, because the dry-boot stub left 0-byte records
in `~/Work/lanes/l0025/`. OpenCode was re-dispatched as a plain `opencode run` (Harness2 cannot
boot the lane).

## M2b: third run, the guest runs the harness (2026-12-10)

The rebuilt CD boots: the agent answered in 31–36 s on all three boots (ledger lines 4–6). Census
`gates=11 pass=10 fails=1 blocked=0`; HEAD still `8dd6a85`.

- **H2-AROS PASS:** boot 6's guest printed 14 `MATCH` and `MISMATCH` for the flipped log.
- **H7 FAIL** (`pass=50 fails=12`): all 12 `level.replay.*` cases are `aros=none`.
  `tests/t-level.cpp:108` writes its log to the repo-relative `build/tests/`, which does not exist
  under `RAM:kitty`, so the round-trip loop skips every room without a FAIL line.
- Boot 4 failed in the prelude (`Can't find AROS:Libs`: the Live CD has no `AROS:`); boot 5 on
  the rooms' repo-relative paths (`t-level checks=15 fails=14`). Both fixed in the runner. A
  refused launch before boot 4 (stale `baseline.done`) spent no boot.
- `build/m2/logs/H2-AROS.out` is garbled.
- **Fourth run:** `BOOTS GRANTED: 7` (one more), seventh addendum: create `build/tests` on the
  guest, fix the log, boot once, re-run H7 and H2-AROS; `t-level.cpp` unchanged, its silent skip
  reported as a finding.

## M2b passes and is committed (2026-12-10)

- **Fourth run, boot 7:** all 11 gates PASS. `CENSUS h7 pass=62 fails=0 blocked=0`, `CENSUS
  h2-aros entries=14 fails=0`; the guest's `t-level checks=135 fails=0`. The owner's host re-run
  gave the same 46 HASH lines as the guest. M2 ("M1 on AROS unchanged") holds on the lane.
- **Review:** six small fixes (stale messages, dead code, no `/tmp` fallback, a failed sha256
  stops the runner, comment wording, one `build/tests` MakeDir), then a dry boot and the H7
  comparer's self and plant checks passed.
- **Committed** as `b5fc658` and pushed; the wiki branch merged as `49b746e`, pushed, and
  `wiki-m2a-commit` deleted. Wiki work now goes on `main` until a prompt pins it again.
- **Open:** `tests/t-level.cpp:108` skips a room silently when its replay log cannot be written.

> **Status: Outdated** (2026-12-10)
> Fixed in `edf751b` (pushed): a known-good room that fails to compile, solve, write its log or load is now a failed check, not a skip. `t-level checks=183 fails=0`, HASH lines unchanged; without `build/tests` it reads `checks=111 fails=12`.

## Owner decisions before M2b

- The boot grant, after reviewing M2a.
- Provisioning the `src/abi/v1/sdk/Developer/include` symlink set `aros-precheck` compares.
- Which AROS compiler builds the H7 binaries: the lane toolchain `make aros` uses, or the gcc
  10.5.0 crosstools `m1-crosscheck` uses.

> **Status: Outdated** (2026-12-10)
> The SDK symlink is provisioned and the compiler is decided: the v1 gcc 10.5.0, the only AROS
> compiler on the host (M2a review and EventSink fix, 2026-12-10). The boot grant and the items
> below remain open; `BOOTS GRANTED` is 0 (M2a committed, 2026-12-10).
- AGENTS.md's Fork/Join-at-M2 line was settled on 2026-12-13 as stale: the deterministic core
  shipped at M1 and was verified across platforms at M2, and the session wiring is M4a's first
  slice. The prompt followed the design; see [open questions](open-questions.md).
- The M1 human gate (three unassisted players) has not run.

## See Also

- [Wiki branch practice](wiki-branch-practice.md)

- [M1 implementation status](m1-implementation.md)
- [M3 implementation status](m3-implementation.md)
- [AROS platform facts](../platform/aros-platform-facts.md)
- [opencode dispatch lessons](opencode-dispatch-lessons.md)
- [Determinism and snapshots](../engine/determinism-and-snapshots.md)
- [Verification and CI plan](verification-and-ci.md)
