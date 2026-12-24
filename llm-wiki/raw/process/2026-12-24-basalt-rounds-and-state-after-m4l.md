# Basalt rounds M4e to M4l, Dell driving notes, and the state after M4l

> Source: the Kitty Claude Code session, 2026-12-24; file times and gate results in build/m4*-run (gitignored), the source tree at b2b7db6
> Collected: 2026-12-24
> Published: 2026-12-24

## The rounds on `basalt/qwen4`

Times are from the task file to the last trajectory entry. "Gates" is the launcher's run on the patch as delivered.

| Round | Brief | Time | Patch | Gates | Changed in review |
|---|---|---|---|---|---|
| M4e chapter play | 8548 bytes | 13:07 to 13:18 | 31194 bytes | 10 of 10 | two fixes |
| M4f saved progress | 6432 bytes | 13:41 to 13:46 | 11536 bytes | 10 of 10 | nothing |
| M4i the hub | 10127 bytes | 21:12 to 21:20 | empty | not run | finished in the session |
| M4j isometric rooms | 13092 bytes | 23:32 to 23:39 | 48361 bytes | 9 of 10 | nothing (the round's gate script was wrong) |
| M4k look per chapter | 8725 bytes | 23:54 to 00:01 | 12620 bytes | 10 of 10 | one comment |
| M4l flat artwork | 16263 bytes | 00:21 to 00:31 | 53618 bytes | 10 of 10 | nothing |

What the difference was: M4i asked for several connected changes across the game, and the model used up its output
limit while reading. The longest brief, M4l, worked: one pure module, exact numbers, a fixed order of steps, and
"write files early". So the breadth of the task matters, not the length of the brief.

- The session writes a prototype first. It gives the exact numbers for the brief, and the result can be compared with
  it frame by frame. When a run fails, the round can be finished from it.
- `<round>_gates.sh` is copied into the sandbox alone. Anything it needs must be named by absolute path (M4j).
- `h2dispatch.sh` refuses to start when the deployed `aros-architecture` skill differs from its source in
  Vulkan4AROS. Another session may be editing it: wait until `tools/archguard/install.sh --check` is clean, do not
  install over that work (M4l).

## Driving the game on the Dell

- FIRE sent while Kitty is still walking in the hub is ignored: wait until she stands still.
- A log cannot be fetched while the game that writes it is running. Quit the game first.
- `--put` to a directory needs that directory to exist, and creating one that exists stops a script.
- Only one session uses the Dell at a time: ask the other one first, and hand it back clean.

## State at b2b7db6

- `src` holds 15415 lines of C and C++, against the cap of 23k.
- A start without options plays the game: Chapter 1 has 12 rooms, Chapters 2, 3 and 4 have three each, 21 in all.
  Chapters 1 and 2 are flat with artwork, 3 and 4 are in isometric 3D. A hub links them.
- Three saved games, saved automatically. Six keys can be changed.
- Works on Linux and on AROS (the Dell, drawn by the processor).

## Known defects and gaps

- Rewind after a JOIN is wrong: `restore_to_tick` replays only the World's own input log, not the join and the
  clones' recorded lines. How rewind should work there is not decided.
- Looks 2 and 3 are small on a 768-line screen. `look_blit_rect` takes the largest whole factor for nearest-scaled
  looks: 640x512 fits once in 1366x768.
- On Linux, changed keys and settings last until the game quits.
- Cause unknown: the first start after a restart of the Dell once lost about 7 seconds of game time.
- No joystick play. The hub is plain squares, and Kitty in 3D is a placeholder.

## Not decided by the owner

- Whether looks 2 and 3 may stretch to the full height at the cost of uneven pixels (the session recommends it).
- How the arrow keys should feel in 3D: the right arrow moves Kitty down and right on the screen.
- Whether the hub also goes from flat to 3D.
- Whether a join gate should be able to ask for a set number of clones.
- How rewind after a JOIN should work.
