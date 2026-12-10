# Dell E6320: M2 harness (H7) and t-flowfield pass on real hardware

> Source: spike-server job output, the fetched `RAM:kitty/out` files and `h7_compare.sh`, Kitty
> session, 2026-12-10
> Collected: 2026-12-10
> Published: 2026-12-10

Owner: "no, the Dell currently rruns ABIv1, it's connected and running atcpbin"; then "Yes, run
both" (the M2 hash check and t-flowfield).

Machine: agent `e6320`, session 1, on the spike server Opencode runs (`serve --port 9292
--bulk-port 9192 --spool build/dellvm/spool`). `Version`: `Kickstart 51.51, Workbench 40.0`.
`Avail` total `4040003760` available. No boot; nothing written outside `RAM:kitty`.

Build: Kitty `main` at `be0de4c`; `make aros-m2` (`AROS-M2 PASS`) and `make aros-m3a`
(`AROS-M3A PASS`), the ABI-1 upstream toolchain from `aros-env.sh`. Package `build/dell/pkg`:
60 files (5 M2 binaries, `t-flowfield`, `run_m2.aros`, the corpus `.krpl`/`.bin`, `flip.krpl`,
rooms, flowfield goldens, `run_ff.aros`), each `--put` to `RAM:kitty`, `put=60 failed=0`.

Runs (on 2026-12-10):
- `Execute RAM:kitty/run_m2.aros` -> rc=0 (1370 ms).
- `Execute RAM:kitty/run_ff.aros` -> rc=0 (17 ms).

Results on the Dell: `t-sim checks=96 fails=0`, `t-snapshot checks=44 fails=0`, `t-input
checks=60 fails=0`, `t-level checks=234 fails=0`, `t-flowfield checks=93 fails=0`; every rc 0;
14 corpus replays checked by kitty-hash, and the flipped-bit known-bad gives
`kitty-hash: MISMATCH want=8b23ab80dfe42602 got=3c0f586972429291` with `rc_h2_flip.txt` rc=1.

H7 (`tests/m2/h7_compare.sh build/dell/linux build/dell/out`): `CENSUS h7 pass=64 fails=0
blocked=2`, `H7 PASS`. The two BLOCKED lines are `H7.stamp.head` and `H7.stamp.tree` ("a stamp
line is missing on one side"): the lane runner writes the STAMP lines and it was not used here.
The HASH lines of t-sim, t-snapshot, t-input, t-level and t-flowfield are identical to Linux,
including the four new `HASH flowfield.*` cases (`flowfield.open c9e8b9388853b14d`).

`RAM:kitty` was left on the Dell.
