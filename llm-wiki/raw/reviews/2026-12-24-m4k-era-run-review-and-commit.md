# M4k look and view follow the chapter: run, review and commit

> Source: the Kitty Claude Code session, 2026-12-24; build/m4k-run and build/m4k-prep (gitignored)
> Collected: 2026-12-24
> Published: 2026-12-24

## The run

`basalt/qwen4` through Harness2, pin b4a8088. It finished the whole brief and reported no departures. All 10 gates
passed on its patch as delivered (CENSUS gates=10 pass=10 fails=0).

## The review

The code does the same as the session's prototype. One change: the comment on `RunArgs.iso` still said "0 without
--iso", which is no longer true.

- A look changed into draws the hub byte for byte as the same look given by `--look` from the start (looks 1 to 4).
- The Vulkan validation layer's own log has no error and no object left over at the end.
- The live gates of M4e to M4j pass on it as well. The M4i gate's hub pictures now pass `--look` with look 1,
  because the hub changes its size with the look.
- archguard 0 ERROR; aros_lint 0 ERR on the AROS program.

## Not done

- Not run on AROS; how long a change of look takes on the Dell is not measured.
- A package for AROS must carry `build/look/l1.lookbin` to `l4.lookbin`. Without them the game keeps its look
  (`look_refused`), and chapters 3 and 4 are still 3D.
- The era palettes and the flat view's artwork: chapters 1 and 2 are still plain squares in the same colours.
