# M3f gates on the Dell E6320

> Source: Dell run in the Claude Code session (build/m3f-dell/: out/, h7.out), 2026-12-16
> Collected: 2026-12-16
> Published: 2026-12-16

On 2026-12-16, on the owner's request ("run the M3f gates on the Dell"), the eleven AROS test
binaries built from `main` at `aebf139` (M3f `2d408ca`) ran on the Dell E6320 (ABI 1, agent
`e6320`, session 3017) from a fresh `RAM:m3f`, with no build folder made by hand. 208 files were
put one at a time after `MakeDir`; `Execute RAM:m3f/m3f.aros` -> rc=0 (1525 ms). No reboot.

Results, every suite rc=0: `t-sim checks=96 fails=0`, `t-snapshot checks=44 fails=0`,
`t-input checks=60 fails=0`, `t-level checks=234 fails=0`, `t-flowfield checks=93 fails=0`,
`t-save checks=182 fails=0`, `t-session checks=44 fails=0`, `t-hub checks=119 fails=0`,
`t-seq checks=133 fails=0`, `t-look checks=353 fails=0` (its first run on AROS). The 15 replays
rc=0; the flipped-bit replay rc=1. t-hub and t-seq passed without the hand-made capture folders
the M3e run needed (the `8a22b65` fix).

H7: `CENSUS h7 pass=87 fails=0 blocked=2`, `H7 PASS`; the two BLOCKED lines are the stamp lines.
The four look hashes on the Dell equal Linux: `HASH look.l1 e09e8659cd69a222`,
`HASH look.l2 21a53fc46024179c`, `HASH look.l3 a6d29d55b010d831`, `HASH look.l4 ae6ae965536d664e`.

Found on the way: one `MakeDir` call with 15 folders returned rc=0 but did not make the last one
(`RAM:m3f/tests/seq/bad`), so every put into it failed with `ProtocolErr: put_begin failed: cannot
open temp file`; a second `MakeDir` for that folder alone fixed it.
