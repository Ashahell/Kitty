# One gate command, run after a dispatch instead of in it

> Source: work in the Vulkan4AROS Claude Code session, 2026-12-23
> Collected: 2026-12-23
> Published: 2026-12-23

## Why

M3u and M3v both hit the 3-hour limit with most gates unrun; M3v's prompt had grown to about 251,000
tokens at about 2 minutes a step. The owner asked for "Build 1, 2 and 4": gates out of the
dispatches, one parallel gate command, and a stack check for AROS builds.

## tools/gates.sh

- Nine gates side by side in a scratch clone: lint, host, hashes, ubsan, rooms, replays, frames,
  aros, stack. It prints only failures and one CENSUS line. Measured: 43 seconds for all nine.
- `--patch FILE` checks an unreviewed patch, and then everything runs in h2dispatch's sandbox. The
  gates come from the checkout and the baselines from the commit, never from the patch; a patch
  that touches the Makefile, check.sh, the replays or a gate tool is named in a note.
- Baselines: `tests/gates/hash_lines.txt` (87 HASH lines and 22 suites) and `frames.txt` (default
  and l2, lavapipe on LLVM 23.1.5; a new Mesa or LLVM may change them). An intended change is
  recorded with `--update` and reviewed as a diff.
- `--extra FILE` runs one more check that only this round needs.

## Dispatches

`tools/h2/h2_dispatch_launch.sh` runs the gates on the run's patch when the session has ended, also
after a timeout, and leaves them in `<out>/gates/`. `<round>_gates.sh` beside the brief is the
round's own gate. `tools/h2/BRIEF_TEMPLATE.md` is the short brief that goes with this: one quick
check for the model, no gate table, no census. M3w was launched before this and still carries its own
gate table.

## Proof

- Known good: M3w's prototype patch passes all nine gates on `3c8c319`.
- Known bad, each caught: r22 with PAR 150 (rooms), a suite dropped from `make test` (hashes), the
  fork hold one tick longer (host and hashes), a tree that does not build, a script that writes
  outside the scratch tree (refused by the sandbox).
- The launcher was run with a stand-in for the model session that returned 5 with a patch: the gates
  ran and the exit code stayed 5. No real dispatch has used it yet.

## Open

- The `stack` gate fails on main: `run_engine`'s chain needs 581,512 bytes with the reserve, the
  limit is 262,144. M3w fixes it. Until then `.aros-project` keeps its old audit command; after
  M3w the push gate can run `tools/gates.sh` instead.
- No `make gates` target yet, because M3w edits the Makefile.
