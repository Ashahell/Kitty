# M2 implementation status

> Sources: M2 AROS dispatch prompt, 2026-12-09; Engine design rev 5, 2026-10-30; AGENTS.md, 2026-11-13
> Raw: [M2 AROS prompt](../../raw/dispatch/2026-12-09-m2-aros-prompt.md); [Engine design rev 5](../../raw/engine-design/2026-10-30-engine-design-rev5.md); [AGENTS.md, 2026-11-13](../../raw/project/2026-11-13-agents-md.md)
> Updated: 2026-12-09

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

## Owner decisions before M2b

- The boot grant, after reviewing M2a.
- Provisioning the `src/abi/v1/sdk/Developer/include` symlink set `aros-precheck` compares.
- Which AROS compiler builds the H7 binaries: the lane toolchain `make aros` uses, or the gcc
  10.5.0 crosstools `m1-crosscheck` uses.
- AGENTS.md puts Fork/Join at M2; the engine design puts M2 at "M1 on AROS unchanged". The prompt
  follows the design; see [open questions](open-questions.md).
- The M1 human gate (three unassisted players) has not run.

## See Also

- [M1 implementation status](m1-implementation.md)
- [opencode dispatch lessons](opencode-dispatch-lessons.md)
- [Determinism and snapshots](../engine/determinism-and-snapshots.md)
- [Verification and CI plan](verification-and-ci.md)
