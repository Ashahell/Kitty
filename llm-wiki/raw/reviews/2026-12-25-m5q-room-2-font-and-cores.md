# M5q: a harder room 2, our own readable font, multiple Cores (2026-12-25)

> Source: Kitty Claude Code session, 2026-12-25
> Collected: 2026-12-25
> Published: 2026-12-25

The owner, after a fresh start that stopped in room 2: "room 2 is too easy, it should be more challenging. Also, the font is hard to read. Feel
free to invent your own, many Amiga games did that. Thirdly, in the story you mention 5 cores: change that to multiple cores." Not committed when
written; the owner has not judged the result yet.

- **D323, room 2 is `r02_gaps`:** two corridors, each with a guard who walks it from end to end; six gaps in the walls are the
  places where he passes her by. Won by walking alone in about 9 seconds, for the player knows no power yet. The guards first
  went as fast as Kathy; the owner lost four times and said "slow the guards", so they go at four fifths of her speed. The route in `t-level` may
  start 20 ticks early or 28 late (it was 8 and 14). `r02_detour` stays in `tests/rooms` for the replay corpus and the AROS M2 harness, but not in the chapter.
- **D324, a new 8x8 font** (`tools/art/font_design.py` draws it and writes the table in `font.cpp`): two-pixel stems, open counters, and an empty
  eighth column. The old letters were eight wide and touched. The story's pages now show capitals and small letters as they are written; menus, hints
  and captions stay in capitals. The splash, menu and Frederick's pictures were redrawn with it: only their text changed.
- **D325, multiple Cores:** the opening says "Multiple Cores lie there, asleep", DOS's page "The way to the Heart is open", and the reboot report
  "ALL CORES ONLINE". The five modules stay five. The chapters themselves did not change.
- **D326, the last arrow pressed wins:** the owner: "the up key seems laggy". With right still down, up asked for a diagonal step into the wall,
  and Kathy stood still until right was let go. Now she goes the way pressed last as soon as it is open, and until then on the way she went. In
  rooms and in the village; only live keys changed (`session_keys`), not the World's rules, logs or replays. Live play has no diagonal steps now.
  `t-session` has four cases that the old handling fails, and the game itself was run with right and up both down.
- **D327, let go is stop:** the owner, after winning room 2 on the second try: "the arrow keys seem to buffer way too much. If the user release a
  key, movement should stop immediately". D285 let up to three taps wait, about half a second of walking on. Now nothing waits once all arrows are
  up. She settles on the nearest cell: at most 4 ticks (0.08 s) after a walk; the first step of a press is still one whole cell (at most 0.16 s).
  A tap waits for the end of the step only while another arrow is down, so that a turn is not lost. Changes D285. A press is two cells from
  0.24 s on (it was 0.28), so the longest tap in the m4o gate is 0.21 s now, not 0.23.
- **D328, room 7 and its green gate:** the owner, in the old room 7: "it's unclear here what Kathy achieves, once she presses fire in the green
  area". She achieved nothing: a semaphore gate opens by itself, FIRE there only jumped, unseen, and the room was a straight walk. Now:
  - Room 7 is `r07_one_pass`: one corridor, two guards, two green gaps that let her in once each. Both are needed; the only way without them
    is a crossing exact to one tick. The guards first went at four fifths of Kathy's
    speed; the owner needed ten restarts, so now it is four sevenths, and each wait leaves about 1.1 s instead of 0.7. Hint: "each green gap lets you in once".
    `r07_sema` stays for the replays and the AROS M2 harness.
  - A small light over a semaphore gate in the flat rooms: green for each time it still opens, red when it is shut.
  - A jump is seen: she goes up half a cell, over her shadow (flat rooms), and up in the 3D rooms too. Only the picture changed.
- **D329, room 8 and the way back:** the owner, in the old room 8: "the purpose of the gates is unclear, also if you botch the 1st one like in the
  screenshot, there's no way to recover".
  - Room 8 is `r08_zigzag`: three green gates join two corridors, each once, with a guard behind the first and the second. The gates are the way
    and the shelter. Each wait leaves about 0.85 s; a run without waiting is caught at 94 of 100 starting moments. `r08_sema_series` stays for tests.
  - When used-up gates cut her off from the exit, the line says "shut in! Backspace: go back" (`session_shut_in`), and after a loss
    "fire: again  Backspace: go back". The rewind key (D287) was there, but no room told of it. The key's name follows the settings.
- **D330, nine lives for each chapter:** the owner: "how many lives should kathy have? In general a cat has 9 lives, but we'll have to see how hard or easy that makes
  the game". GDD v3a has NINE LIVES: a loss rewinds up to 9 s, lives refill at checkpoints. Offered nine for each room or for
  each chapter, the owner chose "nine per chapter": they carry over between rooms.
  Restarts of the owner in Chapter 1: room 2 one (four before it was eased), rooms 4 and 5 four each, room 7 ten, rooms 3 and 6 none.
  - Caught (or starved) costs a life, and FIRE goes three seconds back, not to the room's start. Backspace (one second) and R (the room again) cost
    one too; not after a win, not at the room's first tick, and with one life left only when she is shut in.
  - At none, the chapter's rooms are to be won again from the first (my choice, told to the owner). It is saved at once, so quitting does not
    undo it. Other chapters and the floppy stay. Finishing a chapter fills the lives; rooms of a finished chapter are free, and so is the swarm's room.
  - A requester's Retry costs nothing. Nine cat's heads at the top left show the lives.
  - Saved in the top byte of `stripes` (the lives lost), so older saves have nine. Losing Chapter 1 leaves a save without flags: the next start
    shows the opening again.
  - Checked by `t-save` and a live gate, `m5q_lives_gates.sh`.
- **D331, the System Request explained, a room 10 with a choice, lives as cat faces:** the owner restarted the old room 10 three times and
  wrote "it's unclear what the system request is, also the life indicators should resemble a cat more".
  - The dialog says what the lit button does: Retry "Back to the start.", Cancel "Go on. The lit x shuts." While it asks, the bottom line
    says how to choose.
  - The cell that a door's Cancel shuts has a red cross; while its door asks, it blinks.
  - New room 10, `r10_two_doors`; its first version had two ways that looked the same and is replaced by D332. `r10_requester` stays for the
    tests.
  - "Shut in!" now also counts what a door has shut.
  - A life is a cat's face with ears, eyes and whiskers; a lost one is its shadow.
  - `UI_QUAD_MAX` is 256 (was 160). `kitty-hash --verbs` refused any door numbered above 1; fixed.
- **D332, room 10 again, two ways that differ:** the owner: "this room design needs improvement. there are two routes, one longer than the
  other but otherwise the same."
  - Above, the short way: a guard at 4/7 of her speed, a door that asks while he comes back, one gap to hide in. With an answer in one second
    the start may be off by about 1.1 s. Running straight through never wins. Freezing him (hold FIRE, room 6) works too.
  - Below, the long way without a guard: two lanes with a crossing. The first door of each lane shuts that lane, so she changes lanes; the
    upper lane's second door shuts the way ahead, the lower one's the crossing behind her.
  - A wrong answer below leaves the short way open. The dialog sits five pixels lower, clear of the room.
- **D333, a guard respects a wall that a door puts in his way:** the owner, on room 12: "the wall is placed, but the enemies ignore it".
  A guard's place came from the clock alone. Now such a wall ends his way: he keeps the side he is on, goes on from where he is at the
  same pace and turns at the wall; with one cell left he stands still; one that stands under the wall steps back.
  - `t-session` tries it at every cell of a way and at 84 moments each. Only two recordings changed, `r12_mixed` and `all_verbs`, the
    ones with a wall on a guard's way; `run_m2.aros` has their checksums too, not run on AROS.

## Checks

- Eight of nine gates pass on the patch; `hashes` names only the four splash pictures, whose text changed. Live gates m4g to m4l, m4n to m4p, m5g
  and m5j pass. The reference pictures of m4l were made again: the only differences were in letters.
- Not run on AROS, neither in a guest nor on the Dell. Room 4, the next with a guard, is now easier than room 2.
