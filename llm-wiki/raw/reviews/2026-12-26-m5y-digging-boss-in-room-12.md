# M5y: the digging boss is Chapter 1's last room

> Source: this session, 2026-12-26, after the owner: "Good, put it in room 12 / I replace the current fight with the digging boss; the other levels stay separate"
> Collected: 2026-12-26
> Published: Unknown

- **D350:** a chapter's room that holds a boss opens the digging game's Level Seven ([M5x](2026-12-26-m5x-digging-built-out.md)) in its place, after the boss pages.
  The other six digging levels are still only there with `kitty --dig`.
  - The chapter's nine lives count there, saved at once. Being caught or crushed goes back about 3 s by itself, without FIRE. Backspace and R cost a life;
    on the last one they work only when she can no longer reach the way out. Out of lives: the chapter starts over, as in the other rooms.
  - The win is saved when she goes out. In a finished chapter the fight is free: nine lives that are not saved.
  - The three boss pages are rewritten: the interrupt, digging, the two ways to stop it.
- The old fight (doors, the green x, the pounce, the guard; D335 to D339, D345, D346) can't be reached in the game any more. Its rules, room file and tests
  are still in the code, and `kitty --room tests/rooms/r12_level_seven.room` plays it. The room file now only marks where the boss is. Not removed: not asked.
- Checks: `tests/t-dig.cpp` has the chapter's rules. The live gate M5q now plays the pages, a catch, the last life, and the end of a won fight; for that end gdb
  takes the boss away and puts her at the way out, so no whole fight is played in the real game by a test. Its three checks of the old fight are gone.
  Nine gates 9 of 9; live gates M4g to M4l, M4n, M4o, M4p, M5g, M5j, M5q pass; M4m not run. Builds for AROS, aros_lint 0 ERR; not run there or on the Dell.
- Not played by hand from the chapter yet. Try it: `(cd build/play-dig12 && ./build/linux/kitty)`, at the clock, with nine lives.
