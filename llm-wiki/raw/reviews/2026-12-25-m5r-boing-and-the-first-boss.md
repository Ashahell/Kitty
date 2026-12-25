# M5r: a real Boing! ball, core components, and the boss of Chapter 1

> Source: this session's work and test runs on Linux, 2026-12-25
> Collected: 2026-12-25
> Published: Unknown

The owner, after finishing Chapter 1: "We're pretty sure the Boing ball looked better than this. Also, once a floppy is found, the game
should be accessible through Frederick. Each chapter should have a challenging final boss. the goal of the Boing! game isn't clear. last:
terminology, we use core, but shouldn't it be core component or something like that?"

## Decisions

- **D334, Boing!:**
  - The ball is a lit globe of 8 by 16 checks on a leaning axis, drawn a pixel row at a time, on a grey wall with a purple grid and with its
    shadow on the wall. Its radius is 30 (was 24), so its path changed too.
  - The goal is on the screen: "Ten floppies are lost. Hit each with the ball!", a line that stays, and a floppy that blinks.
  - Frederick tells about a found disk once; after that FIRE beside him starts the game at once, won or not (`disk_mine`).
- **Wording:** Exec, Intuition, Graphics, DOS and Layers are "core components" in the story (was "modules"). The places keep the name Core
  (the 68k Core), since they are processors. The reading of the owner's remark is mine, not confirmed.
- **D335, bosses:** each chapter gets one (owner). Chapter 1 has the first, `r12_level_seven`; it takes the place of `r12_mixed`, which
  stays for the tests. Chapters 2 to 5 have none yet.
  - Level Seven is an interrupt: `Forbid()` stops tasks, not interrupts, and level 7 of the 68000 cannot be masked. So holding FIRE stops the
    guard in the room but not the boss.
  - It takes the shortest way to her (`boss_step`). Walls and doors she has not answered stop it. It wakes once she leaves the start.
  - A wall that falls on it is a hit (`boss_hit`): it goes back to its lair, rests 1.5 s and comes back a fifth faster. Three hits end it, and
    only then does the exit work. Four doors, so one may miss; after two misses the game says "it got away!".
  - The window at the first door is 35 ticks, 0.7 s (27 before D336), and shrinks with its pace.
  - Two pages (part `boss1`) tell about it when she enters. In this room the dialog opens on Cancel, not Retry.
  - `kitty-solve` searches a boss room one hit at a time: it shows that the room can be won (608 ticks), not that this is the quickest.
- **D336, a lost fight can be undone:** the owner played it, lost six lives and wrote "We pressed backspace twice, the boss can't reach us, but we
  can't get out or proceed". Two mistakes: after two misses Backspace went back one second only, so it cost a life and the fight stayed
  lost; and the wall of the door by the exit fell in the way of the fourth door.
  - The game keeps the World every two seconds while the room can still be won, the last two of them (`room_safe`). When it can no longer be
    won, Backspace goes back to the older one, however long ago (`room_unlose`, `session_put`). This holds for every room.
  - After a catch the boss is back in its lair and rests.
  - It starts slower, at 18 ticks a cell (was 14), then 15 and 12.
  - The wall of the door by the exit moved from (1,6) to (4,2). All four walls now shut ways out of the lair, and none shuts her in.
- **D337, shutting the boss in wins too:** the owner played again (caught four times, not won) and wrote "this room apparently only accepts one
  solution, while there are multiple solutions that prevent the enemies from reaching Kathy. More than one win scenario should be accepted",
  and asked "Do interrupts run?". They do not: they come in, and a handler runs; the page says "still came in" now.
  - The exit opens when the boss is gone, or when no way is left from it to the exit (`sim_boss_shut`; a door still to be answered counts as
    a way). In this room that means all four walls down with it inside.
  - The fight is lost only when the last wall is down and the boss is still outside (before: after two misses). A last wall that hits always
    wins, since it sends the boss home.
  - After Backspace out of a lost fight the boss is home too; the owner was caught one second after such a return.
  - The log says how the fight goes (`boss tick=... hits_left= doors_left= shut=`) and who caught her (`caught ... by=boss|guard`).
- **D338, the guard is a fifth slower:** asked whether to take the guard out, the owner chose "Slow the guard: the guard stays but walks slower; the
  boss and the room don't change". It walks 20 ticks a cell (was 16).
  - Slower is not simply easier. The time to slip past it grows from 20 ticks to 29 (at 32 ticks a cell even to 56), but she then waits longer
    and the boss, which rests only 1.5 s after a hit, comes up behind her. Wins in blind runs, about 815,000 for each pace: 35 at 16, 32
    at 18, 63 at 20, 46 at 22, 33 at 24.
  - With a rest of 3 s and the guard at 24, a scratch build won 141 of 397,000, about eight times as often as at 16 with the old rest. Offered
    to the owner, not decided.
- **D339, the pounce:** the owner asked "can kathy actually fight the boss and the guard? we've only tried avoiding and trapping?" and chose:
  "Build the pounce. Works on the guard and the dazed boss, only in this room; walls still win too".
  - It works only in a World with `WF_POUNCE`, which a room with a boss has. No other room changes.
  - FIRE is the jump that was there already (16 ticks). In the air she can step onto the guard, or he onto her: he is out for 150 ticks
    (three seconds), lies still, is harmless and not in the way. FIRE beside him without an arrow jumps the way she faces (as over a block).
  - A wall that hits the boss no longer sends it home at once: it lies dazed for 150 ticks beside the wall, on the side she can reach
    first, then goes home and rests. A jump on it then is one more hit. An awake boss catches her in the air too.
  - Dazed counts as home for "shut in", so a last wall that hits still wins.
  - Doors in this room always open on Cancel. Before, they went back to Retry once the boss was gone, and FIRE threw the win away.
  - Stars over whoever is out, the line "it is dazed! jump on it: fire", and a third page, "Pounce". The room's PAR is 900 ticks (was 700).
  - Blind runs: with pounces at the right places 22,146 of 687,553 won (3.2%), without 587 of 758,359 (0.08%).
  - Known: a jump lasts a third of a second, so one press too early lets the guard catch her; pressing again and again works.
- **D340, the story as README files:** the owner asked: "all storyline text and notes should be visually resemble a readme from the 1980's".
  - Every page of `core_awakening.story` is a text file in a viewer's window of Workbench 1.x: blue, white and orange, a striped title
    bar with the file's name (`SYS:README.1st`, `68k:README`, `68k:note.txt`, `FF1121:README`), text from the left margin,
    a banner of stars or a title with `=====` under it, and `-- More (50%) --` or `-- End (100%) --` with a cursor.
  - The ring of the core components is drawn with letters (`+---+`, `|`, `v`). C's notes stand in a frame of letters.
  - Kathy and Frederick keep their pictures; the window stands beside them.
  - The Archivist's README before the end moved from the code to the story file (part `readme`). His `Short:/Author:` head is from the GDD,
    though that form is Aminet's, of the 1990s.
  - `r_page_colours` sets three palette entries for these frames only, so the pages look the same in every era.
  - Not changed: the credits, the captions in the village, hints and the reboot.
  - `data/readme` (C's three older notes, not shown yet) is plain ASCII now.
- The next free decision number is D341.

## Checks

- `t-session` (`test_boss`), `t-boing` and the other unit tests pass. Eight of nine gates pass; `hashes` names only the splash pictures' lettering
  and `r12_mixed` (D333). Live gates m4g to m4l, m4n to m4p, m5g, m5j and m5q pass. m5j's kicks were retimed for the bigger ball, and m5q
  has a run at the boss.
- The boss's 3D figure was looked at in Chapter 4's style; Chapter 1 is flat and does not use it.
- After D336 the same tests and gates were run again, with the same result; m5q got a check of the way back.
- After D337 again the same result. `t-session` tries all 16 sets of walls with the boss inside and outside, and plays one shut-in win past
  the guard. In 1.4 million blind runs with random waits: 192 shut-in wins, 54 by three hits, about 97% caught. A shut-in win was also
  played by keys in the game, in a copy of the room without the guard. m5q's check of the way back uses room 8 now.
- The owner has played the boss before D337, not since (D338 and D339 were checked by the same tests and gates; both pounces also by keys in the game); this Boing! has not been played by hand yet. Not run on AROS or the Dell. m4m not run.
