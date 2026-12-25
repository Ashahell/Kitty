# M5c: the story around the last room, and FORBID in it

> Source: the Kitty Claude Code session, 2026-12-25
> Collected: 2026-12-25
> Published: 2026-12-25

The owner said: "start on the missing parts of the finale". Made by the session itself, not a dispatch. The decisions
below are the session's own; the owner has not looked at them yet.

## What changed

- **D300, the keyboard node:** `keys=x,y` on a forkjoin gate. In a room where holding FIRE makes a clone, holding it on the
  node is FORBID. r55_finale has one now, and behind lock 2 a guard too fast to pass. Shortest win 333 ticks, 7 verbs, 2
  clones (it was 292, 6 and 2). r51 to r54 are unchanged.
- **D301, the swarm:** `data/story/swarm.room`, played before the last room, once in a saved game. It cannot be won: one cat
  gets through the gate, the others queue. It ends 4 seconds after the third clone. With music on, each clone silences
  one of the four channels.
- **D302, the README and the Contribs:** the Archivist's README fills the screen until FIRE. Then the residents of the hub
  come to the Heart as the Contribs, 9 seconds, FIRE skips. After that the last room starts. Progress flag bit 60 says the
  story was seen; leaving halfway shows it again from the start.
- **D303, the credits** roll up under the hub, 20 seconds. They replace the five cards of D299.

## Checked

- All 9 gates pass (AROS build and aros_lint included). Only r55's replay changed.
- The live gates M4i to M4p without M4m pass. M4i now also plays the swarm, the README and the Contribs, and leaves halfway.
- Played live with injected keys from the swarm to the credits. Vulkan validation: 0 messages.
- Without the keyboard node r55 has no solution up to 350 ticks. A search to 381 ran out of budget.

## Not as in GDD v3 3.3

- The Contribs are the hub's residents with a text. They do not hold locks in the last room.
- The swarm counts clones, not where they stand: clones that never walk to the gate end it too.
- The game has no music of its own, so the thinning is heard only with `--music FILE`, and was not listened to. The ending
  has no sound of its own.
- The README is in capitals: the font's small letters cannot be read at this size.
- Not played or measured on the Dell.
