# M3t palette pass v0: run, review and commit

> Source: Harness2 run logs, census and the reviewer's own re-checks in the Kitty session, 2026-12-22
> Collected: 2026-12-22
> Published: 2026-12-22

## Run

One run on `nvidia/qwen/qwen4-35b-a3b`, pinned to `9261d33`, from 07:13 to about 08:17, exit 0.
Census `CENSUS chain ok gates=15 pass=15 fails=0 blocked=0`. New files: `data/pal/ch1.kpal`,
`ch2.kpal`, `ch3.kpal` (40 lines each), `tools/pal_check.h` (43), `tools/pal_check.cpp` (141),
`tests/t-palcheck.cpp` (248); `Makefile` and `tools/kitty-pal.cpp` changed. Departures it
reported: three existing Makefile lines each gained an entry (`.PHONY`, the `test` loop, the
kitty-pal link); the Vulkan4AROS tree moved during the run from `2ff5e40e` to `1bd27188`
through activity outside the round; the audit read `0 error(s), 0 warning(s)` on both.

## Reviewer's re-checks (scratch worktree at 9261d33 plus the patch)

- `make palcheck`: `palcheck ok` for l1, l2, l3 with `colours=4`, `colours=16`, `colours=23`;
  `palsystem ok files=3`.
- ch1 with slot 3 `255 136 1`: `palcheck off art=data/splash/l1.ksplash x=170 y=58 rgb=ff8800
  pixels=1901`, rc 1. Wrong era pairs: `reason=level`; l4.klook: `reason=profile`. A ch2 copy
  with slot 25 changed: `palsystem diff … slot=25`.
- `make test` 22 suites; `t-palcheck checks=86 fails=0`, two runs identical; HASH78 equal;
  `HASH pal.ch1 6f53dd59247c30f8`, `HASH pal.ch2 3283c78812eecf1a`,
  `HASH pal.ch3 3091630688cf08fd`; replays 44 OK; ubsan and lint rc 0; `m0.palbin` unchanged.
- Frames: default and l2 unchanged; l1 with `--palette build/pal/ch1.palbin` logs
  `palette=ch1 n=32`, `validation_messages=0`.
- Six AROS gates PASS; Vulkan4AROS audit at `1bd27188`: `0 error(s), 0 warning(s)`.
- Plant (a), the last pixel skipped: `t-palcheck checks=86 fails=1`.
- No defect found in review.

## Commit

Applied on `main` as `a910f97` on 2026-12-22, on top of six commits pushed from elsewhere
during the run (AGENTS.md guardrails, a Makefile change, the AROS project gate hooks); on that
tree `make test` 22 suites, `make palcheck` and six AROS gates PASS.
