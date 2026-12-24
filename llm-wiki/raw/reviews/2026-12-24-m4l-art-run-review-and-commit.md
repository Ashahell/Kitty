# M4l artwork for the flat rooms: run, review and commit

> Source: the Kitty Claude Code session, 2026-12-24; build/m4l-run and build/m4l-prep (gitignored)
> Collected: 2026-12-24
> Published: 2026-12-24

## The run

`basalt/qwen4` through Harness2, pin 523719c. All 10 gates passed on its patch as delivered. Landed unchanged.

## The review

- Compared step by step with the session's prototype over all rooms and replays, in both eras, also while recording,
  frozen, lost, with clones and with too little room for quads: 18376 frames, 0 different.
- 12 compared pictures: 0 pixels different.
- The live gates of M4e to M4k pass on it as well.
- `t-roomart`: 220 checks. archguard 0 ERROR; aros_lint 0 ERR on the AROS program.
- After applying it to main: CENSUS gates=10 pass=10 fails=0.

## Not done

- The hub is still plain squares, Kitty in 3D is still a blocky placeholder, and menu, hint, hub and 3D rooms keep
  the built-in colours.
- Tested on the Dell before the commit: see the Dell record of the same day.
