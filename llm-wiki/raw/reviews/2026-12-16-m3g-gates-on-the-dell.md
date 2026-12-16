# M3g gates on the Dell E6320

> Source: Dell run in the Claude Code session (build/m3g-dell/: out/, h7.out), 2026-12-16
> Collected: 2026-12-16
> Published: 2026-12-16

On 2026-12-16, on the owner's request ("run the M3g gates on the Dell"), the eleven AROS test
binaries built from `main` at `3d22fc5` (M3g `ff474e6`) ran on the Dell E6320 (ABI 1, agent
`e6320`, session 3017) from a fresh `RAM:m3g`. The folder tree was made parents first, at most
five folders per `MakeDir`; 208 files were put in batches of 30; `Execute RAM:m3g/m3g.aros` ->
rc=0 (1579 ms). No reboot.

Results, every suite rc=0: `t-sim checks=96 fails=0`, `t-snapshot checks=44 fails=0`,
`t-input checks=60 fails=0`, `t-level checks=234 fails=0`, `t-flowfield checks=93 fails=0`,
`t-save checks=182 fails=0`, `t-session checks=44 fails=0`, `t-hub checks=119 fails=0`,
`t-seq checks=133 fails=0`, `t-look checks=777 fails=0` (M3g's encode/decode, `look_check` and
`look_blit_rect` checks, their first run on AROS). The 15 replays rc=0; the flipped replay rc=1.

H7 against Linux at the same commit: `CENSUS h7 pass=87 fails=0 blocked=2`, `H7 PASS`; the two
BLOCKED lines are the STAMP lines.

Not run: M3g's lavapipe render gates (S-ab, S-levels, S-coverage) need the engine itself. The
Dell has `LIBS:vulkan.library` (and `LIBS:vulkan.library.1124`), but the engine was not run there.
