# M4o: every tap is a step, and the characters glide

> Source: the Kitty Claude Code session, 2026-12-24; picture in build/m4n/glide.png (gitignored)
> Collected: 2026-12-24
> Published: 2026-12-24

The owner found the game "very slow" with the 3D keys. The host was 86% idle and an earlier run had kept 50 ticks a
second for 7 minutes with no tick dropped. The owner's run lasted 5274 ticks and ended one cell from the start: its
hash af48bfd97e4bb172 equals a run with exactly one step. The World moves an actor after 8 ticks (0.16 s) of a held
direction and forgets the ticks when it is let go, so a shorter tap did nothing. Fifteen taps of 60, 100 or 140 ms
moved Kitty nowhere; taps of 180 and 220 ms each moved her one cell. Earlier tests always held the keys. She was also
drawn on whole cells only, so she jumped 6.25 times a second.

## Decisions

- D285: in live play every press of an arrow is at least one cell. The Session keeps the keys and makes each tick's
  line from them (`session_keys`): a step that has begun runs to its end; after the press's first step a further one
  ends only when it is three quarters done (6 of 8 ticks), so a press up to 0.26 s stays one cell. Up to three taps
  wait for their turn. Taps left from the walk do not answer a requester. A press of fire within one tick counts too.
  The rules of the World, the logs and the replays are unchanged: a log holds the lines that came out.
- D286: Kitty and the clones are drawn gliding between cells, in the flat rooms, the artwork and 3D (`glide.h`). It is
  picture only. A step that is given up slides back. A replay of a log is still drawn on whole cells, because its
  pictures are compared. Patrols and Kitty in the hub glided already.

## Checked

`t-session` 201 checks and `t-roomview` 314, 0 fails; all 9 project gates; the live gates of M3x to M4n and a new one
(taps of 5 to 230 ms each one cell; the picture changes in every tick of a walk). Broken copies of the first step, the
queue, the fire tap, the dialog rule, the far jump and the clones' direction are caught. aros_lint 0 ERR.

A trap: `tools/gates.sh` without `--patch` tests the commit, not the working tree. And `t-fuzz` takes 11 s since M4m
added a room; its gate now allows 15 s, and its broken rewind is planted in the Session, where D280 moved the replay.

Not run on AROS yet. How the arrow directions feel in 3D is still open.
