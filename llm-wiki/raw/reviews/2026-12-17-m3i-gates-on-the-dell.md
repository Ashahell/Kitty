# M3i gates on the Dell E6320

> Source: the spike-server run on the Dell (agent `e6320`, session 3017) in the Kitty session; logs in build/m3i-dell/
> Collected: 2026-12-17
> Published: 2026-12-17

On 2026-12-17, on the owner's request, the eleven AROS test binaries from `main` at `50a522b`
(M3i) ran on the Dell from a fresh `RAM:m3i`, with no reboot. The package was the M3h one with the
rebuilt `t-look` (M3i's only test change, the `look_is_lit` checks): 226 files, sent in batches of
30, every put `sha_ok=True`. The 17 folders were made parents first, at most five per `MakeDir`.

`Execute RAM:m3i/m3i.aros` -> rc=0 (1790 ms).

- Every suite rc=0: `t-sim checks=96`, `t-snapshot checks=44`, `t-input checks=60`,
  `t-level checks=234`, `t-flowfield checks=93`, `t-save checks=182`, `t-session checks=44`,
  `t-hub checks=119`, `t-seq checks=133`, `t-look checks=1015`, each `fails=0`.
- All 15 replays rc=0 (r43_forkjoin included); the flipped replay `rc_h2_flip` rc=1.
- `CENSUS h7 pass=87 fails=0 blocked=2`, `H7 PASS`; the 2 blocked lines are the STAMP lines.

M3i's render gates (FS_lit, the lit pipelines) need the engine, which has not run on the Dell.
