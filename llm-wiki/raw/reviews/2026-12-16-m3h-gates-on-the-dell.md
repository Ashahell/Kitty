# M3h gates on the Dell E6320

> Source: the spike-server run on the Dell (agent `e6320`, session 3017) in the Kitty session; logs in build/m3h-dell/
> Collected: 2026-12-16
> Published: 2026-12-16

On 2026-12-16, on the owner's request, the eleven AROS test binaries built from `main` at
`f104a13` (M3h) ran on the Dell from a fresh `RAM:m3h`, with no reboot. The package was the M3g one
plus the new palette fixtures (`tests/pal/bad/` 16 files, `tests/pal/good/m0_hi.kpal`,
`data/pal/m0.kpal`): 226 files, sent in batches of 30. The 17 folders were made parents first, at
most five per `MakeDir`, and every one was there.

`Execute RAM:m3h/m3h.aros` returned rc=0 in 1617 ms. Every suite rc=0: t-sim `checks=96 fails=0`,
t-snapshot `checks=44 fails=0`, t-input `checks=60 fails=0`, t-level `checks=234 fails=0`,
t-flowfield `checks=93 fails=0`, t-save `checks=182 fails=0`, t-session `checks=44 fails=0`, t-hub
`checks=119 fails=0`, t-seq `checks=133 fails=0`, t-look `checks=1011 fails=0` (the same count as
on Linux; the palette record, its checksum and the `.kpal` parser's refusals ran on AROS for the
first time). The 15 replays rc=0; the flipped replay rc=1.

`CENSUS h7 pass=87 fails=0 blocked=2`, `H7 PASS`: every HASH line equals Linux, the four
`look.*` lines included. The two BLOCKED lines are the STAMP lines, which only the lane runner
writes. The render gates (the 32-entry uniform, `--palette`, the shift) need the engine, which has
not run on the Dell.
