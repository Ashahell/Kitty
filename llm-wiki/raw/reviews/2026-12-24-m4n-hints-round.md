# M4n: hints in the rooms, and what FIRE does when a room is over

> Source: the Kitty Claude Code session, 2026-12-24; pictures in build/m4n (gitignored)
> Collected: 2026-12-24
> Published: 2026-12-24

The owner tried the 3D keys in `r02_detour`, opened alone, and reported that the arrows stopped after the green tile.
Replaying the keys gave the same: the room is won the moment Kitty steps on the exit, a won World is inert, and FIRE
did nothing because a single room has no next one. In a chapter FIRE went on correctly. Nothing on the screen said
so, and r03 does not say that FIRE jumps. The owner asked for both hints.

## Decisions

- D283: a room file may have one `HINT text` line between PAR and GRID, at most 36 plain letters. It shows on a small
  panel at the bottom while the room is played, in place of "ESC: MENU". It is not in the RoomBin, so no compiled
  room, hash or replay changes. In a room with a HINT, an open recording says how to end it. Rooms with one:
  r03, r06, r09, r10, r21, r24, r26, the first that need each move.
- D284: when a room is over, the same line says what FIRE does: next room, try again (after a loss), play again (a room
  opened alone), workbench (after a chapter's last room). FIRE now also restarts a room opened alone, on a new press only.

The lines show only while a player plays in a window or full screen, never in a replay of a log or a headless run.

## Checked

All 9 project gates; the live gates of M3x to M4l and a new one for this round; compiled bins of r03, r10 and r26 equal
to before; four broken copies caught; aros_lint 0 ERR, archguard 0 ERROR. Three older live gates were updated for the
new behaviour: M4e (FIRE restarts a single room), M4g (another room for a picture), M4l (r09 and r21 references, which
differ only in rows 242 to 253). The M3z gate failed once with other gates running beside it and passed twice alone.

Not run on AROS yet. The owner has not said yet how the arrow keys feel in 3D.
