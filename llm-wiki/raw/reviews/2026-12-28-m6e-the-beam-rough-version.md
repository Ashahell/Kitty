# M6e: The Beam, a rough version; no more numbers of rooms (D366 to D369)

2026-12-28. Built and tested, not pushed yet.

## The owner

- Beat the wild pointer (D365) at the second try: 5 hits, 3 clicks in, 4 lost, 43 seconds. All seven levels of Chapter 2 are now won by hand.
- In the old Chapter 3, rooms 1 and 2: "It's not obvious what this has to do with the beam that the readme mentioned. Also, this room is too simple. No hints about the amount of rooms please. The next room is hardly more difficult than the one before it. We need more variation. Also, no boss?"

## No numbers of rooms (D366)

- Gone from: the line after a won room ("room done. fire: next"), the places in the village, the story pages of every chapter, the digging game's texts.
- The save slots show the chapter a game is in ("CHAPTER 3") instead of rooms won of all.

## The Beam (D367): `--beam [1-3]`

- **What is true:** the picture is drawn by a beam, line by line, from the top; the Copper has a list of waits for a line and settings of a register, mostly colours; the blitter moves pieces of picture.
  Graphics writes the Copper's list. AROS does it in `arch/m68k-amiga/hidd/amigavideo/amigavideo_hiddclass.c` (`populatebmcopperlist`, `setcoppercolors`).
- **What is made up:** that a block is no longer solid when its colour is switched off. On the real chips only its look would change.
- **The game:** Kathy falls through the picture, the beam comes after her. Red blocks are solid or blue ones, never both; FIRE changes which. She runs and jumps, by the pixel, no longer by the cell. Behind the beam the picture is painted.
- **1 Ahead of the beam:** falling, colours, static that hurts. **2 Copper lines:** a thin line sets the colour when she passes. **3 The blitter:** pieces of floor that go to and fro.
- **The Copper's list:** six pieces in each level, off the short way. They are not needed to win; at the end each is one band of colour in the picture.
- Caught by the beam or in static: back to the last safe floor. No lives in the rough version. The beam waits until she moves, and never is more than six rows behind.
- **Tests** (`t-beam`): a search wins every level, with a choice every 6 and every 12 ticks, and finds the whole list; standing still and only pressing FIRE do not win. Shortest ways are 7 to 11 seconds; a player needs longer.
- Not there yet: story pages, the floppy, the way in from the village. The old rooms of Chapter 3 are still in the game.

## Checks

- Nine gates and 15 live gates pass; M4m not run. M4l failed once: its picture of the village still had "THE BEAM 0/4". Only those letters differed (514 pixels, rows 216 to 222), so the reference picture is new.
- There is no live gate for The Beam yet; the running game was looked at in pictures of all three levels.
- `t-beam` also passes with the address and undefined-behaviour checkers. AROS build, aros_lint 0 ERR; not run there or on the Dell.

## The owner plays it; level 1 eased (D368, 2026-12-28)

- All three levels won: 77, 55 and 39 seconds; caught 10, 5 and 2 times; 4, 5 and 4 of 6 lines of the list. Eight of the ten in level 1 were at two places: static under the blue hole (row 23), and the fall where FIRE must be pressed in the air above static (row 35).
- The Lost Clicks was also started from Frederick's shelf, by hand, for the first time.
- The owner: "Ease it, then the boss / I fix level 1's two traps, then build a rough Copper Run".
- **Now** both places in level 1 have a floor under them instead of static. The harder forms of both are at the end of level 3, which is 12 rows longer, with two more safe floors.

## Copper Run, a rough version (D369): `--beam 4`, or after level 3

- **The boss is The Masterpiece**, a picture of a cat that never wants to be finished (`src/disk/copper.cpp`). Kathy flies between the beam and the picture and shoots paint down at it.
- **The Copper paints the field in red and blue bands that move up.** Her paint has the colour of the band she is in; a tile takes only its own colour, from the top of its column down. Blots of her band's colour do no harm, the other ones bring the beam 20 pixels closer. A whole column sends it back 8.
- It is lost when the beam comes to the picture before that is finished (about 100 seconds without a hit). From a third of the picture on it sways and throws three blots at a time, and a brush comes to wipe out a finished tile unless she shoots it.
- At the end the beam draws the whole picture, and Graphics wakes.
- **Tests** (`t-copper`), 20 fights each: a computer player who looks 20 ticks ahead wins all, also when it chooses only every 20 ticks, in 26 to 29 seconds; one with the same aim who never dodges wins 10. Standing still loses. A person needs longer; nobody has played it by hand yet.
- Live gate `m6e_beam_gates.sh` (not in git, as the others): caught, R, out by the menu, the boss lost.
- Checks (D368, D369): nine gates and 16 live gates pass, M6e's own among them; M4m not run. AROS build, aros_lint 0 ERR; not run there or on the Dell.
