# M5w: the digging game, a rough version

> Source: this session, 2026-12-26, after the owner: "Build the rough version / I build three small digging levels and the boss; the current fight stays in"
> Collected: 2026-12-26
> Published: Unknown

- Why: the owner said the present fight does not play like Boulder Dash ([storyline, draft 2](../game-design/2026-12-26-storyline-draft-2.md), 5.2).
- **D347:** `src/disk/dig.cpp`, a game of its own beside the story; Chapter 1's room 12 and its boss are unchanged. `kitty --dig` starts it, `--dig N` at
  level N (1 to 4). Nothing of it is saved, and no floppy or place in the village leads to it yet.
- Rules, in whole cells, 50 ticks a second:
  - She digs by walking (8 ticks a cell, as in the rooms); FIRE with an arrow digs or takes the next cell without going.
  - A block that hangs shakes for a beat, then falls a cell every 8 ticks. It rolls off a resting block. She carries one that rests on her head; a
    falling one crushes her. Held against a block for 8 ticks she pushes it, sideways, if there is room.
  - Free bytes stay where they are. With enough of them the way out opens. A guard that is crushed leaves one.
  - Guards (16 ticks a cell) keep a wall at their left. The boss (14 ticks, 2 less after each hit) takes the shortest way through what is dug; it can't dig.
  - After a hit the boss is dazed for 2 s, walks home and rests 1.5 s. Its home has one door: a block down there shuts it in and wins as well.
  - Nine lives. A loss takes one and goes back about 3 s; the boss is then dazed for 2 s where it was, not put home, so
    that going back can't hand her the win (the shortcut found in M5v). Backspace costs a life, R (again) too; never the last one.
- Levels: Free bytes (6 of 9), Rolling blocks (8 of 13), The guards (8, of which 7 lie there, so one guard must be crushed), Level Seven.
- Checks: a search found a winning run of each level (38, 70, 78 and 77 steps of 0.16 s; no person plays like that), kept in `tests/t-dig.cpp`; also
  shutting in, being crushed, lives, going back, every picture. Shutting in is tested from a set-up moment, not in a run from the start.
  Nine gates 9 of 9; live gates M4g to M4l, M4n, M4o, M4p, M5g, M5j, M5q pass; M4m not run. Builds for AROS, aros_lint 0 ERR; not run there or on the Dell.
- Not played by hand yet. Rough on purpose: Chapter 1's colours only, borrowed music, no sounds, no page before it.
- Try it: `(cd build/play-dig && ./build/linux/kitty --dig)`
