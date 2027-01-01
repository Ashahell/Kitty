# M6b: The Screens, a rough version with windows and sliding screens

> Source: this session, 2026-12-27, after the owner: "Build a rough version / I build a few small levels with sliding screens and windows; the old rooms stay in"
> Collected: 2026-12-27
> Published: Unknown

- **D353:** `--screens [1-6]` opens a puzzle game of its own (`src/disk/screens.*`), beside the story. Chapter 2 still has its three clone rooms.
- **Rules:**
  - Kathy walks on windows only; the ground of a screen is no floor. Windows that touch or overlap can be crossed; the one in front counts.
  - On a striped title bar, FIRE and an arrow move the window with her on it and all that is in it. It stays on its screen, and never goes under
    another window where she stands.
  - On a depth gadget, FIRE sends the window to the back when nothing is in front of it, otherwise to the front, as Intuition's own gadget does (AROS `rom/intuition/inputhandler_support.c`, `GTYP_WDEPTH`).
  - The front screen's title bar slides that screen down, only up and down as on the Amiga; the screen behind it shows above it.
  - All messages open the way out. No enemies, no lives, no clock. Backspace takes back one move of a window or a screen (64 of them), R starts the level again.
- **Six levels:** Move a window; It all comes along; Front and back; Two windows; Slide the screen; All together.
- **Found by a search over every state:** each can be won, in 16, 47, 55, 52, 50 and 66 steps with 1, 2, 4, 4, 6 and 7 uses of a window or screen. None on foot alone;
  levels 3 and 6 not without the depth gadget.
- The look is Workbench 2's, as on the chapter's pages, with colours of its own (`SCR_COLOUR`). Sounds: eight, through D349. The music is borrowed.
- **Not there:** sizing a window (draft 2 names it), clones, the boss The Pointer, a floppy, a way in from the village.
- Checks: `tests/t-screens.cpp` (winning runs, undo, random keys, every picture); a new live gate M6b. Nine gates 9 of 9; live gates M4g to M4l, M4n to M4p, M5g, M5j,
  M5q, M6b pass; M4m not run. Builds for AROS, aros_lint 0 ERR; not run there or on the Dell. Nobody has played it by hand.

## The owner's first play, and D354 (2026-12-27)

- The owner solved levels 1 to 5 without undo or R, with 1, 3, 4, 5 and 11 moves (fewest: 1, 2, 4, 4, 6), and got stuck in level 6: "this seems unsolvable?". It was not:
  a search from the picture's position found a way in 28 steps. The way out's route ran on under another window, which no level had shown, and a fixed title bar looked like floor.
- "Make all three / I add the in-between level, clearer title bars and the H hint key" (**D354**):
  - **Level 6 is now "Under a window"** (30 steps, one FIRE on a depth gadget); "All together" is level 7. `--screens [1-7]`.
  - **Title bars that are no floor** are drawn as walls. One Kathy can drag keeps its stripes.
  - **H shows the next useful move:** the cell to stand on, a frame where the window or the screen comes, and a line of text. `screens_hint.cpp` searches from where she is, 300 places a tick,
    for the way out or for a place on the level's known shortest way. H reaches a room only when the player gave that key no other task.
- **The depth gadget's rule was wrong:** it asked whether the window was the frontmost of all, so a first press could do nothing to see. Now it asks whether another window covers it, as Intuition does.
  Level 3 needs 2 presses instead of 4.
- Tests: from the start of each level and from 413 positions after random play, following the hints always led out (at most 13 hints; none "too far"); from the owner's position, 8 hints.
  Nine gates 9 of 9; live gates M4g to M4l, M4n to M4p, M5g, M5j, M5q, M6b pass; M4m not run. AROS build, aros_lint 0 ERR; not run there or on the Dell.
- **M5j's gate was unreliable by itself:** its fixed kicks in Boing! won only about 67% of simulated runs. A kick every 70 ticks won all 3000; the gate then passed six times out of six.

## She pushes by hand: D355 (2026-12-27)

- The owner: "the gameplay is ok, but does it make sense to move windows around that require Intuition while we're actually trying to fix Intuition at this point?", then
  "Let her push by hand / I add the opening page, the pushing and the small reward; puzzles stay the same".
- **D355:** Intuition is asleep, so nothing in The Screens obeys by itself. Kathy moves everything by hand, which she can because AmigaOS tasks share all memory.
  - **Opening page** (`PAGE push`, before level 1 only): nobody hears the mouse, so she pushes.
  - **Pushing:** she leans into it; the window sticks, then jerks on, with dust and a scrape. If it can't move, she shakes.
  - **The depth gadget is dead:** grey, with an orange corner to take hold of when she is in that window. FIRE lifts the window off the others and drops it behind or before them. The rule and the
    puzzles are unchanged; it takes 14 ticks instead of none.
  - **The reward** after level 7: a pointer comes, clicks, and moves the window she stands on, though its title bar never moved for her. Then everything else goes dark, and the page `PAGE moves`
    follows: Intuition hears the mouse but sees only her. This leads to Graphics (Chapter 3).
- **Bent on purpose:** on a real machine Intuition needs Graphics to slide a screen (AROS `rom/intuition/screenposition.c:186`, `ScrollVPort`) and Layers to move a window
  (`inputhandler_actions.c:453`, `MoveSizeLayer`). Both still sleep, so Kathy stands in for them too, and Intuition's first move works for her window only.
- **To settle with the boss:** draft 2's boss, The Pointer, is a pointer gone wild. It has to come before this ending, in which the pointer is tame.
- Tests: `t-screens` plays all seven levels up to the waking; the live gate M6b plays level 7 with keys, through the waking and its page to the village.

- **Set aside (2026-12-27):** the owner was not convinced that this repairs Intuition, and neither was I. It is kept for Chapter 4; see M6c.
