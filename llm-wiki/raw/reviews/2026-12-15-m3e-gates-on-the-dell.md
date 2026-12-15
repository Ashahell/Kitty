# M3e's gates on the Dell (2026-12-15)

> Source: Claude Code session, the owner's request "run the M3e gates on the Dell"; logs in build/m3e-dell/
> Collected: 2026-12-15
> Published: 2026-12-15

On 2026-12-15 the M3e gates ran on the Dell E6320 (ABI 1), agent `e6320`, session 3017, through
the owner's `dellvm` spike server. No reboot; every job was an exec, a put or a get. Everything
stayed in `RAM:m3e/`.

Base: `main` at `11cbb88` (M3e is `aaeff50`). Binaries from `make aros-m2 aros-m3a aros-m4a
aros-m3d aros-m3e` (all five `PASS`): kitty-hash, t-sim, t-snapshot, t-input, t-level,
t-flowfield, t-save, t-session, t-hub (first run on the Dell) and t-seq. 117 files were put one at
a time. The run script is `tests/aros/run_m2.aros` with `RAM:kitty` changed to `RAM:m3e`, plus
lines for t-hub and t-seq. `Execute RAM:m3e/m3e.aros` took 1525 ms.

## First run

- rc 0 and 0 fails: `t-sim checks=96`, `t-snapshot checks=44`, `t-input checks=60`,
  `t-level checks=234`, `t-flowfield checks=93`, `t-save checks=182`, `t-session checks=44`.
- All 15 replays rc 0 (r43_forkjoin with `--session`); `rc_h2_flip` rc 1.
- `t-hub checks=119 fails=17` and `t-seq checks=133 fails=25`, rc 1. Every failure was a
  bad-fixture case whose captured Guru line was empty (`guru got: ` with nothing after it). The
  tests send stderr to `build/m3d/t-hub-guru.txt` or `build/m3e/t-seq-guru.txt`, with
  `/tmp/kitty-t-hub-guru.txt` and `/tmp/kitty-t-seq-guru.txt` as fallbacks. On a fresh guest
  neither `build/m3d` nor `build/m3e` exists and there is no `/tmp`, so `freopen` fails and
  nothing is captured. Their HASH lines were already identical to Linux.

## Second run, with the scratch folders

After `MakeDir RAM:m3e/build/m3d RAM:m3e/build/m3e`, t-hub and t-seq ran again:
`t-seq checks=133 fails=0`, `t-hub checks=119 fails=0`, both rc 0, and the same HASH lines.

## Hash comparison

`tests/m2/h7_compare.sh build/m3e-dell/linux build/m3e-dell/aros`:
`CENSUS h7 pass=83 fails=0 blocked=2`, `H7 PASS`. The 83 are the 64 HASH lines of t-sim,
t-snapshot, t-input, t-level, t-flowfield, t-session and t-hub, the 4 `seq.*` lines and the 15
replays. The 2 blocked lines are the stamp lines, which only the VM lane runner writes.

## Open

t-hub and t-seq need a round build folder (or `/tmp`) to capture the parser's Guru line, so on a
fresh AROS tree their bad-fixture checks fail without it.

## Fix (same day)

On the owner's go-ahead ("Yes, fix the tests"), t-hub and t-seq now make `build/` and their round
folder (`build/m3d`, `build/m3e`) with `pl_make_dir` before capturing, as t-save does; the real
`fs.cpp` is linked into the host, UBSan, aros-m3d and aros-m3e builds. Committed as `8a22b65`.

Checks: `make test`, `make test-ubsan` and `kitty-lint src` rc 0. With `build/m3d` and `build/m3e`
removed on the host, both tests recreate them and pass. HASH lines unchanged; `AROS-M3D PASS` and
`AROS-M3E PASS` at `und=0 r12=0`. On the Dell from a fresh `RAM:m3fix` with no build folder:
`t-hub checks=119 fails=0`, `t-seq checks=133 fails=0`, both rc 0, HASH lines identical to Linux,
and `RAM:m3fix/build/m3d/t-hub-guru.txt` and `RAM:m3fix/build/m3e/t-seq-guru.txt` were created.
