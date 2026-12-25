# M5f: FIRE jumps the block by itself

> Source: the Kitty Claude Code session, 2026-12-25
> Collected: 2026-12-25
> Published: 2026-12-25

The owner played the game after M5e and wrote, with a picture of Kitty beside the block in room 3 (`r03_block`): "music approved,
but we can't jump over this?" So the splash's theme (M5e) is approved, and room 3 was not passable for a player who did not know how.

## The cause

A jump lasts 16 ticks (0.32 s) and a step into the block's cell takes 8. The arrow had to be down already, or follow FIRE within
about 0.15 s. FIRE alone did nothing that could be seen. Played with injected keys, 4 of 6 usual ways failed: FIRE and right 0.3 s
later, FIRE and right 0.6 s later, FIRE and then taps, right and then a FIRE tap. The replays and the solver press exactly in time, so no test saw it.

## What changed

- **D307:** FIRE beside a block carries Kitty over it, to the cell behind it, in the direction she last went or tried to go. No
  arrow is needed. An arrow that is down goes first, as before. Only the live keys changed (`session_keys`): the World's rules, the
  logs and the replays are as they were. A rewind in the jump does not go on with it.

## Checked

- `t-session`: FIRE alone, FIRE with right 0 to 40 ticks later, back over the block, turned away from it, a rewind in the jump.
- The six ways above, in the game with injected keys: all six now win the room.
- All 9 gates (hashes and replays unchanged), and the live gates M4g to M4p without M4m.

## Open

- The jump has no picture of its own: she glides over the block.
- `r03_block` is the only room with a block.
