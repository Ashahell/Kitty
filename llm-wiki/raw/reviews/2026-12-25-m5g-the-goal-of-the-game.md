# M5g: the game says what its goal is

> Source: the Kitty Claude Code session, 2026-12-25
> Collected: 2026-12-25
> Published: 2026-12-25

The owner played rooms 3 to 8 and wrote: "It all works so far, but the player has no clue what the objective of the game is".
GDD v3 has the goal (3.1 the frozen System and the circular wait, 3.2 a module per Core), and the art bible asks for scenes at the
start of a chapter and when a module is freed. None of it was in the game: a player saw key hints in 12 rooms, and the story only
before the last room. Made by the session itself; the wording and the decisions are the session's own, drafted from the GDD.

## What changed

- **D308, the opening:** a fresh game starts with two pages: "The System has frozen" with a ring of the five modules, each waiting for
  the next, and "You are Kitty": go through the five Cores and free a module in each. The splash's theme stops dead there.
- **D309, a page per Core:** entering a Core with no room won shows its name, the module to free, what that module does, and how many
  rooms there are. After the Core's last room a page says the module is free, and the ring has lost its arrows to and from it. After Chapter 5
  the warm reboot tells it, as before. FIRE goes on; the menu works over the pages. The bells of the README play; the credits' piece when a
  module is free.
- **D310, while playing:** under the hub the door says "The 68k Core 8/12" and "Fire: free Exec" (it said "clock 8/12", "fire: enter"). Room 1
  says "walk to the orange arrow". After a win: "Room 3 of 12 done. Fire: next".
- `--no-story` leaves the pages out, for tests. Headless runs never have them. A saved game that was begun does not get the opening.

## Checked

- `t-menu`: every page, for every Core and every set of free modules, fits (at most 149 of 160 quads).
- All 9 gates. The live gates M4g to M4p without M4m, and the new `m5g_story_gates.sh`: a fresh game through chapter 1 into the next Core, the
  menu over a page, a Core that was begun, NEW GAME, and a start without arguments.
- Changed in the live gates: `--no-story` in M4i, M4k, M4l and M4o; M4g and M4n test "ESC: MENU" in a copy of room 1 without its line. Four
  reference pictures of M4l are new: only the rows of the changed text differ (the old ones are in `m4l_ref_before_m5g`). M4o's
  window for the recorded walk now runs from tick 66 to 97 (it was 62 to 91); it failed now and then with 23 ticks where it wants 24.

## Open

- The owner has not seen it. The GDD gives story and dialogue to a human lead: the texts are a draft.
- Room 2 and the first patrol rooms (4 and 5) say nothing of their own; nor does room 7, the first with a semaphore.
- Not run on the Dell.
