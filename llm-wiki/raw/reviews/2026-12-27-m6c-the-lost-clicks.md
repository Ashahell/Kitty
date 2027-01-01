# M6c: The Lost Clicks, a rough version for Chapter 2

> Source: this session, 2026-12-27, after the owner: "We're not entirely convinced this makes sense yet. Can windows be shown at all without Intuition? We need a game here that results in Kathy fixing Intuition and we're not convinced this is it. Whe need your brutally honest opinion", then "Build three levels / I build three rough levels; the window puzzles stay aside for Chapter 4"
> Collected: 2026-12-27
> Published: Unknown

- **The Screens (M6b) is not Chapter 2's game.** Without Intuition a window is only a frozen picture, and nothing Kathy does there repairs anything. The window puzzles stay in the code with `--screens`,
  set aside for Chapter 4 (Layers): what is in front and what is hidden is Layers' work. They need a new reason, opening and ending there; D355's pages speak of Intuition.
- **D356: The Lost Clicks**, `--clicks [1-3]` (`src/disk/clicks.*`), in the spirit of Lemmings (1991). Kathy does Intuition's own work: she gets each click and key press to the program it is for.
  Intuition acts only when an event reaches it: it is an input handler (AROS `rom/intuition/inputhandler.c:141`, priority 50). So in the story it isn't broken; it waits for something that never comes.
- **Rules:**
  - They walk by themselves, 24 ticks a cell: straight on, and where they can't, to the right, the left or back. A sign turns them. A hole swallows them. A click in a program for keys is lost, and the other way round.
    After 90 cells one gives up.
  - Kathy walks through them. FIRE turns the sign she stands on, FIRE and an arrow set it at once; the sign shows over her head. FIRE picks up a plank, and puts it over or takes it from the hole she looks at.
    FIRE on a lever opens or shuts the gate. (Now a register: see below.)
  - Enough of them home wins the level; too many lost ends it, and FIRE or R starts again. No lives, no undo.
- **Three levels:** This way (switches and a register; 10 of 16), Mind the gap (one plank for two holes, four groups of five; 12 of 20), Who gets what? (clicks and keys from both sides, two signs; 14 of 20).
- Scripted play wins each, also with a pause of 25 ticks before each thing Kathy does; without her all three are lost.
- **Not there:** the boss (the wild pointer, scattering them; one click through to Intuition wakes it, and that click moves the first window), an opening page, a floppy, a way in from the village, music of its own.
  Chapter 2 keeps its three clone rooms until the owner likes this.
- Checks: `tests/t-clicks.cpp`; a new live gate M6c. all nine gates and the live gates M4g to M4l, M4n to M4p, M5g, M5j, M5q, M6b, M6c passed; M4m not run. AROS build, aros_lint 0 ERR; not run there or on the Dell. Nobody has played it by hand.
- **M4l's live gate failed once** on the version before this: it wants frame 190 of a four-second run, and with everything running side by side three runs only came to 170 to 183. Alone it passes. It now runs alone.

## A circuit board (2026-12-27)

- The owner: "consider making the GFX more like Kathy is reconnecting circuit pathways or dataflows or clearing registers that were blocked by Deadlock?"
- Done, with the rules and the three levels otherwise unchanged:
  - The floor is copper lines on a board; the signs are switches; a hole is a line Deadlock broke, and sparks; the plank is a loose wire that bridges a break.
  - The gate and its lever became one thing: **a register full of red bits**. Kathy clears it with FIRE from the cell before it, for good. In level 1 she walks to it at the end of the line.
  - **The light:** the route a click would take now is lit from the port, with data running along it, up to the break, the register or the program. It turns green when it ends in a program.
  - The chips in the background carry the real names: the mouse button and the keyboard come in through an 8520 CIA, the mouse's other buttons through Paula.
- Its colours are its own (`CLK_COLOUR`).
- To keep in mind: draft 2's Chapter 6 is about the processors, and must not look like this board again.
- Checks after this change: the same gates, all passed; M4m not run. AROS build, aros_lint 0 ERR; not run there or on the Dell.

## The first try by hand, and four changes (D357, 2026-12-27)

- The owner lost level 1 four times without one click home, and asked with a picture: "They never reach the end?" All six switches were right; the register was still blocked. The clicks turned round
  at it and walked up and down until they gave up, so the route looked wrong. The first three tries were over after 17 seconds.
- A search through all 8192 settings of level 1 (six switches, register blocked or clear) found that more than half sent the clicks round in circles, with nothing to say so.
- The owner: "Make all four / I add the queue, circle warning, clearer bottom line and calmer start; nothing committed".
- **D357:**
  - **A queue:** clicks wait before a blocked register, each in a cell of its own, and are not lost there. Cleared, they all go on. In a ring of waiting clicks without a register the queue lets go.
  - **Circles:** a route that never ends is lit red.
  - **The bottom line** says where the line leads now: a break, the red register, a circle, or whole. The break or the register flashes. Below it stands what FIRE does here, or a tip.
  - **A calmer start:** level 1 sends its first click five seconds after she first turns a switch.
- `t-clicks` plays level 1 in all 8192 settings: 66 lead home, 66 to the register, 3556 into a break, 4504 in a circle, and each ends as the board says. All queues at the register come home without a loss once it is cleared.
- Checks: nine gates; the live gates M4g to M4l, M4n to M4p, M5g, M5j, M5q, M6b, M6c; M4m not run. AROS build, aros_lint 0 ERR; not run there or on the Dell.
- **The owner's next try:** level 1 won, ten home and none lost, after 2058 ticks (41 seconds, reading time included). Level 2 was lost once after 871 ticks, with none home: it still starts by itself.
- Names: the keyboard and the left mouse button come in through CIA-A, the right and middle buttons through Paula. So level 2's "PAULA" fits right clicks only (from memory, not looked up).

## The wire could not be taken back (D358, 2026-12-27)

- The owner lost level 2 five times, none home, and wrote: "We can only place the wire once and there's no 2nd wire?", then "the game doesn't have to explain picking up the wire again, but we couldn't do that".
- A fault, not a missing hint: she took the wire only from the cell she looks at, and pressing towards a wire walks her onto it. So she could only take it back if she had not moved since she placed it.
  The scripted play never moved in between, and so never met it.
- **D358:** FIRE takes the wire from before her, from under her, or from any other side. When she stands on it, she hops off and looks at the break. The yellow frame shows which wire.
- `t-clicks` now walks over the wire and away, and takes it back from three sides and from on top. All five cases failed before the fix.
- Offered, not decided: level 2 starting when she has the wire, one group at a time, a longer way between the breaks, right clicks for Paula; level 3 starting when she sets a switch.
- Checks: nine gates; the live gates M4g to M4l, M4n to M4p, M5g, M5j, M5q, M6b, M6c; M4m not run. AROS build, aros_lint 0 ERR; not run there or on the Dell.
- **The owner's next try:** level 2 won at the first go, 12 home and 1 lost, in 37 seconds. So the wire was the trouble, not the level. Level 3 lost twice, with 8 and then 11 home of the 14 needed.
- **Level 3 won at the owner's third go**, 14 home and 5 lost, in 35 seconds. All three levels are now won by hand.
- The same run went on into Chapter 1 from the start: one life lost in room 2, four in room 4, four in room 5, and so the chapter began again (nine lives for a chapter). After going back (150 ticks) she was caught again within 86 and 118 ticks in room 4, and within 182 and 86 in room 5; the log doesn't give the time of the last one.

## The boss: The Pointer (D359, 2026-12-27)

- The owner, after winning all three levels: "Build the pointer boss / I build The Lost Clicks' boss next; Chapter 1 stays as it is".
- `--clicks 4`, and after level 3. The mouse pointer has gone wild. Draft 2 planned it as a duel; it is one now on The Lost Clicks' board: Kathy, made to chase the pointer, plays her own game.
- **The pointer** flies to a cell, aims (a flashing frame), and pokes: a switch there turns, a click under it is lost, those within two cells run back, and Kathy is knocked over for 40 ticks if she stands there.
  Then its tip is stuck for a moment. It goes first for a click that is almost there, then for a switch on a whole line, else for any click.
- **The pounce:** FIRE beside a stuck pointer. Each catch dazes it for 60 ticks and makes it faster; from the second on it sometimes feints. The fifth time she keeps it, and carries it.
- **Two ways to win:** with the pointer caught, one click to Intuition is enough; past a free pointer it takes three. Twelve lost clicks lose the fight. New clicks keep coming. The fight starts when she first turns a switch.
- **The ending:** Intuition wakes; the click, with the pointer tame, takes the first window by its title bar and moves it.
- Scripted fights, 40 for each player: a quick one wins all, in about 25 seconds; one that takes one chance in four wins 36, in about 35 seconds; mending the line once and never fighting wins 2.
- **Not there:** an opening page, a floppy, a way in from the village, music of its own, more levels. Chapter 2 keeps its clone rooms.
- Checks: nine gates; the live gates M4g to M4l, M4n to M4p, M5g, M5j, M5q, M6b, M6c (now with the boss, lost without a fight); M4m not run. AROS build, aros_lint 0 ERR; not run there or on the Dell.
  No gate plays the boss to the end in the running game; `t-clicks` does, by the rules alone.
- **The owner beat the boss at the first go**, in 2372 ticks (47 seconds, looking around included), with three clicks through and 9 of 12 lost. The log doesn't count catches, but the owner's picture shows it: caught 0 of 5. It was won by sneaking three clicks past; **the pounce has not been landed by hand yet**.
- **The pointer's shape** was wrong ("If this is supposed to be a classic mouse pointer, it looks wrong?"): drawn freehand. It is now Workbench's own pointer, pixel for pixel from AROS (`images/pointers/Normal/classic.png`), twice as large.
  That picture is grey; the red with a cream and a black edge is Workbench 1.x's, from memory: no page found gave the colours.
- The log now counts the catches (`caught=`).
- Checks after the new shape: nine gates and the live gates as before all pass; M4m not run. M6c failed first, because it did not know the new `caught=` in the log line; it was adapted and passes. AROS build, aros_lint 0 ERR; not run there or on the Dell.

## Sneaking past it is harder (D360, 2026-12-27)

- Asked whether the pounce was missed or not needed, the owner: "I didn't need to / I make sneaking past harder, so the pounce matters; its timing stays".
- Measured over 200 scripted fights: a player who only mends the line and never means to pounce won 96 to 100 in 100.
- **D360:** five clicks, not three, past a free pointer; and it rests 30 ticks after a stab, not 70 (less with each catch). Aiming, the time it is stuck and the daze are as before. With the pointer caught, one click is still enough.
- Now, over 200 fights: only sneaking wins 34 to 39 in 100; every scripted player who pounces wins all; one who takes half the chances 88 in 100, a quarter 63 in 100. `t-clicks` holds sneaking to at most half of 40 fights.
- Checks: nine gates and the same live gates all pass; M4m not run. AROS build, aros_lint 0 ERR; not run there or on the Dell.
- **The owner's next try:** the boss lost three times, with 1, 3 and then 4 of 5 catches, after 48, 36 and 38 seconds; none through each time. So the pounce can be landed by hand, and is learnt. Left as it is for now;
  if it stays at four, a catch could give back a lost click.
- The owner: "This is a tad too hard". **D361:** each catch gives one lost click back. Over 200 scripted fights: half the chances taken wins 96 in 100 (was 88), a third 86 (73), a quarter 76 (63), only sneaking 44 (34 to 39).
  Two clicks back was measured too, and helped sneaking more (up to 52).
- Checks: nine gates and the same live gates all pass; M4m not run. AROS build, aros_lint 0 ERR; not run there or on the Dell.
- **The owner beat the harder boss at the second go**: first lost with 4 of 5 catches (47 seconds), then won with all 5, five clicks through and 3 of 12 lost (49 seconds). The Lost Clicks is now won by hand from the first level to the boss.
