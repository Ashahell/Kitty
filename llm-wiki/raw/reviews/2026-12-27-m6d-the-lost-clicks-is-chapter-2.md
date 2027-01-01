# M6d: The Lost Clicks is Chapter 2

> Source: this session, 2026-12-27, the owner: "Make it Chapter 2"
> Collected: 2026-12-27
> Published: Unknown

- **D362: Chapter 2 is The Lost Clicks** ([M6c](2026-12-27-m6c-the-lost-clicks.md)), three levels and the Pointer. It opens from the shop in the village, The Screens' place, at the first level that is not won, and is saved after every level.
- **The chapter file:** `CLICKS n` is a level of the game in a room's place, `FLAGS n` leaves the chapter's first n flags alone. Chapter 2 has `FLAGS 3`: bits 12 to 14 were the clone rooms' (r21 to r23), its own are 15 to 21 (15 to 18 before the three new levels, below).
  A save that won all three clone rooms has the whole chapter and its floppy; one that won one or two starts the chapter anew.
- **Lives** do not count here: a level that is lost starts again by itself, as in the rough version.
- **Pages:** before the first level (`core2`, two pages, rewritten: the clicks still set off, none arrives), before the boss (`boss2`, two: who the Pointer is, how to tame it), then `free2` as it was.
- **The floppy, FF 1123:** it falls out of the Pointer. Frederick has a page for it (`disk3`) and a third place on his shelf; from there the game runs from level 1 to the boss. `stripes` and `authors` bit 2.
- **The clone rooms** are no longer in the game; their files and tests stay until the owner is happy with the chapter. The clone is now first met in Chapter 3, so r31 has the hint "hold fire: record a clone". Its pages do not explain clones yet.
- **Tests:** `t-roomview` (the new words, the flags), `t-menu` (every page in every look, the shelf), and the live gate `m6d_chapter2_gates.sh` (git-ignored): in by the village, level 1 won and saved, level 2 opens; resuming; the boss's pages; an old save; Frederick's page and shelf.
  No gate wins the boss in the running game. Seen once by hand in a throwaway build whose boss gives up after two seconds: floppy, save, Intuition's pages, and the Beam opens.
- **Two live gates failed at first and were adapted** (git-ignored): M4k and M4l took Chapter 2's first room for a clone room. They now have a chapter file of their own with it. M4l's reference picture of r31 was replaced: only the new hint at the bottom differs (rows 484 to 507).
- Checks on the final version: nine gates; the live gates M4g to M4l, M4n to M4p, M5g, M5j, M5q, M6b, M6c, M6d; M4m not run. AROS build, aros_lint 0 ERR; not run there or on the Dell.

## Three more levels before the boss (D363, 2026-12-28)

- The owner: "Build all three / I add three levels before the boss, each with something new; the boss stays as it is".
- **Level 4, Every other one:** a black switch flips over by itself after each one that passes. Clicks and keys take turns, mostly; two of a kind in a row must be put right by hand, at two switches far apart. 25 of 32 home.
- **Level 5, Hand in hand:** switches of one colour (red, orange, green; one, two, three dots) turn together. Two lines, one for clicks and one for keys; one of the 64 settings brings both home (found by a search, held by `t-clicks`).
  Nothing comes until she turns a switch, then after 15 seconds, or at once when both lines are whole. 18 of 24 home. A line that leads to the wrong program says so (`CE_WRONG`).
- **Level 6, A bug in the line:** a red bug runs along the lines, faster than the clicks and slower than Kathy, and eats the clicks it meets. It turns round before her; switches turn it, but never send it back where it came from; a break swallows it. Four come, from two sides. 20 of 30 home.
- **The boss is level 7 now** and has not changed. Its flag moved from bit 18 to 21: no save in any test folder had used bits 15 to 18 yet. From here on new levels must not shift it.
- `--clicks [1-7]`.
- **Scripted players:** each new level is won by a player who thinks up to 80 ticks before every move, and lost when nobody plays. The one for level 6 looks ahead 230 ticks, so it says that the level can be won, not how hard it is. Nobody has played them by hand yet.
- Checks: nine gates; the live gates M4g to M4l, M4n to M4p, M5g, M5j, M5q, M6b, M6c, M6d all pass; M4m not run. AROS build, aros_lint 0 ERR; not run there or on the Dell.

## The owner plays levels 1 to 4; level 4 again, the README, the shelf (D364, 2026-12-28)

- **From the village:** levels 1 and 2 won at the first try with nothing lost, level 3 at the third. Level 4 lost five times (at best 23 of 25 home), then quit.
- The owner: "make sure this readme is technically accurate. Also, Frederick shouldn't mention the amount of lost disks. Thw level is too hard and not fun."
- **The README of The Screens** left out input.device. Now: the chips notice each click and key, they go to input.device, and from there to Intuition.
  Checked in the AROS source: `rom/devs/input/processevents.c:193` and `:226` (it opens keyboard.device and gameport.device), `rom/intuition/inputhandler.c:141` (Intuition is an input handler, priority 50).
  The left mouse button and the keyboard are read through CIA-A, the right and middle buttons are not (`arch/m68k-amiga/hidd/mouse/mouseclass.c:67-71`, `hidd/keyboard/kbdclass.c:37`). So level 2's chip and one of level 5's are "8520 CIA" now, no longer "PAULA".
- **Frederick** shows only the disks he has: no rows for lost ones, and not who has them. His pages name no number of lost disks either.
- **Why level 4 was no fun:** two switches far apart, and one flip missed turned everything after it the wrong way.
- **Level 4 now:** one line, three black switches. The first sends them left and right by turns, the other two up and down by turns. They come in groups of four or eight, and in each the first and the third differ, and so do the second and the fourth.
  So she sets the two side switches for the first two, and the rest of the group sorts itself. A mistake spoils one group, not the level. 24 of 32 home; a scripted player who waits 3 seconds before every move loses none; nobody playing: 8 home, lost.
- **Fault made and fixed on the way:** six groups in a level, but the table of the lines' ends had room for four (seen as a red line in a picture). Both sizes come from `GROUPS` now; `t-clicks` also run with the address and undefined-behaviour checkers.
- Checks (D364): nine gates and the same 15 live gates pass; M4m not run. AROS build, aros_lint 0 ERR; not run there or on the Dell.

## The boss is a wild pointer (D365, 2026-12-28)

- The owner, about the boss's page: "this doesn't make sense, technically. the mouse pointer is generated by circuitry, but can't attack it"; then "make it a wild pointer".
- **Why the old page was wrong:** the mouse pointer is a hardware sprite, a picture at a position that software sets. It can touch nothing, and without Intuition it would stand still.
- **Now** the boss is a wild pointer: an address that led to Intuition until Deadlock changed it. Every write through it ruins other memory; a classic Amiga has no memory protection. It only looks like the mouse arrow.
- **Its address stands beside it** (`clk_address`), five hex digits. Every cell has its own; every catch puts one digit right (green), and `$05C38` is Intuition's. That address, and that pouncing repairs digits, are made up.
  It stands under the row the pointer is on, so that it hides no switch.
- **New texts:** both pages before the fight, the tips and the bottom line, Frederick's page and his shelf. The counter says "hits" instead of "caught". At the end the real mouse pointer comes, because Intuition moves it again.
- **The fight has not changed:** no rule, speed or count.
- The owner's run before this: level 4 (the new one) won at the first try, 24 home and 5 lost, 67 seconds; level 5 at the fourth try, nothing lost in the winning one, 37 seconds.
- Checks (D365): nine gates and the 15 live gates pass; M4m not run. AROS build, aros_lint 0 ERR; not run there or on the Dell. Nobody has fought it by hand with the address yet.
