# M4c's gates on the Dell (2026-12-15)

> Source: Claude Code session, the owner's request "run the M4c gates on the Dell"; logs in build/m4c-dell/
> Collected: 2026-12-15
> Published: 2026-12-15

On 2026-12-15 the M4c gates ran on the Dell E6320 (ABI 1), agent `e6320`, session 3017, through
the owner's `dellvm` spike server. No reboot; every job was an exec, a put or a get. Everything
stayed in `RAM:m4c/`.

Base: `main` at `a2ab180` (M4c is `dd43462`). Binaries from `make aros-m2 aros-m3a aros-m4a`
(`AROS-M2 PASS`, `AROS-M3A PASS`, `AROS-M4A PASS`): kitty-hash, t-sim, t-snapshot, t-input,
t-level, t-flowfield, t-save, t-session. Package: 64 files, 776K, with the 15 replay logs and
compiled rooms, tests/rooms/ (13 rooms, r43_forkjoin included), tests/rooms-bad/, tests/flowfield/,
and flip.krpl (r06_forbid.krpl with one bit flipped 8 bytes from the end).

The committed guest script tests/aros/run_m2.aros was stale: it was last generated at `b5fc658`
and had no r43 line. Re-running tests/m2/gen_run_m2.sh added
`kitty-hash r43_forkjoin.bin r43_forkjoin.krpl --session --name r43_forkjoin --check 31f3cd4ca0b63db7`.
The Dell ran that script (RAM:kitty renamed to RAM:m4c) plus t-flowfield, t-save and t-session.

`--put-tree` failed on the Dell: the guest's tar answered `tar: object not found` for the
`RAM:_putdir_m4c.tar` path. The files went up one `--put` each instead (all PASS).

Execute RAM:m4c/m4c.aros: rc=0 (1808 ms).

Dell results:
- t-sim checks=96 fails=0
- t-snapshot checks=44 fails=0
- t-input checks=60 fails=0
- t-level checks=234 fails=0
- t-flowfield checks=93 fails=0
- t-save checks=182 fails=0
- t-session checks=44 fails=0
- all 15 replays rc=0, r43_forkjoin included (`--session`); the flipped log rc_h2_flip rc=1 (MISMATCH, as required)

tests/m2/h7_compare.sh, Dell against Linux (same commit): `CENSUS h7 pass=75 fails=0 blocked=2`.
The 75 cases: t-sim 18, t-snapshot 11, t-input 5, t-level 12, t-flowfield 4, t-session 10, and
15 replays. The 2 blocked lines are the STAMP lines, which only the VM lane runner writes.
Among them: `GATE H7.replay.r43_forkjoin PASS 31f3cd4ca0b63db7`,
`GATE H7.session.forkjoin_join PASS a12131a0e1a70e47`,
`GATE H7.session.forkjoin_blocked PASS bf8d012403414883`,
`GATE H7.session.forkjoin_dead_clone PASS 893a8c8161cdb6a5`.

Quirk, not new: rc_kitty-hash.txt reads rc=0 because its Echo follows the flip line's Echo, so it
records that Echo's rc; the earlier Dell run's rc_kitty-hash.txt reads rc=0 as well. The
known-bad's own result is rc_h2_flip.txt (rc=1).
