# M3j gates on the Dell E6320

> Source: the spike-server run on the Dell (agent `e6320`, session 3017) in the Kitty session; logs in build/m3j-dell/
> Collected: 2026-12-17
> Published: 2026-12-17

On 2026-12-17, on the owner's request, the eleven AROS test binaries from `main` at `8305535`
(M3j) ran on the Dell from a fresh `RAM:m3j`, with no reboot. The package was the M3i one with the
rebuilt `t-look` (M3j's only test change, the `look_point_lights` checks): 226 files, sent in
batches of 30, every put `sha_ok=True`. The 17 folders were made parents first, at most five per
`MakeDir`.

`Execute RAM:m3j/m3j.aros` -> rc=0 (1719 ms).

- Every suite rc=0: `t-sim checks=96`, `t-snapshot checks=44`, `t-input checks=60`,
  `t-level checks=234`, `t-flowfield checks=93`, `t-save checks=182`, `t-session checks=44`,
  `t-hub checks=119`, `t-seq checks=133`, `t-look checks=1022`, each `fails=0`.
- All 15 replays rc=0; the flipped replay `rc_h2_flip` rc=1.
- `CENSUS h7 pass=87 fails=0 blocked=2`, `H7 PASS`; the 2 blocked lines are the STAMP lines.

M3j's render gates (the point lights in FS_lit) need the engine, which has not run on the Dell.
