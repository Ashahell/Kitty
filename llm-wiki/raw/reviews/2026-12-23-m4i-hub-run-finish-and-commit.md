# M4i the hub and chapters 1 to 4: run, finish and commit

> Source: the Kitty Claude Code session, 2026-12-23; build/m4i-run and build/m4i-prep (gitignored)
> Collected: 2026-12-23
> Published: 2026-12-23

## The run

`basalt/qwen4` through Harness2, pin 6ec07b0. It stopped after about 7 minutes and 41 messages with an empty
patch: it had read code, then reported hitting its output limit and proposed splitting the task in four. No
gates ran. The round was too large for this model in one dispatch. The owner chose "Finish it here"; the
result is the session's own prototype, reviewed and tested.

## Decisions as built

- D264: chapters 2 to 4 have chapter files, three rooms each: ch2 r21, r22, r23; ch3 r31, r32, r33;
  ch4 r24, r25, r26. `chapter_won` says whether every room of a chapter is won. A chapter opens when
  the one before it is won.
- D265: Kitty walks in the hub; walls stop her, and FIRE at an open building enters its chapter. Closed
  buildings are dark.
- D266: starting without options, or with `--game`, plays the game: room 1 of chapter 1 for a new player,
  the hub at the current chapter with saved progress. FIRE after a chapter's last room returns to the hub.
  The old test scene now needs an option, such as `--spv`.
- D267: a WORKBENCH row in the menu leads from a room to the hub; two caption lines in the hub show the
  building, the rooms won and what FIRE does.

## Fixed in review

A room file refused during play closed the chapter for good, so FIRE did nothing in the hub afterwards. The
game now returns to the hub and can go on.

## Checks

- All 10 gates pass (the nine standard ones, and the live gates of M4e, M4f, M4g, M4h and M4i as the
  tenth). aros_lint on the AROS binary: 0 ERR. archguard on src: 0 ERROR.
- t-hub 140 checks, t-menu 210, t-roomview 301, no failures.
- Four broken copies are caught: every chapter open, no return after a refused room, no step timer, the
  WORKBENCH row in the wrong place. The first two are caught by the live gate only, not by a unit test.
- The nine rooms of chapters 2 to 4 are won with directions and FIRE alone, by replaying their recorded
  solutions, not by playing them through in the window.
- The M4g gate's mouse run now passes `--spv build/spv`, because a start without options changed meaning.

## Open

- Not run on AROS or the Dell; a physical keyboard is untested there.
- The hub is still coloured squares, every chapter has the same graphics level, a joystick cannot play.
