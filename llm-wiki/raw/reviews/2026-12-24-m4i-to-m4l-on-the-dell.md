# M4i to M4l on the Dell: hub, chapters, looks and artwork

> Source: the Kitty Claude Code session, 2026-12-24; captures and logs in build/m4l-dell (gitignored)
> Collected: 2026-12-24
> Published: 2026-12-24

Build: main at 523719c plus the M4l patch, landed afterwards unchanged. Full screen, 1366x768, drawn by the
processor: llvmpipe (LLVM 20.1.0, 256 bits). No graphics driver was used.

## Passed

- Plain start as a new player: room 1 with the artwork; winning saves and opens room 2; quit from the menu, rc 0.
- Plain start with a saved game: opens in the hub; Kitty walks; the closed shop cannot be entered; FIRE enters
  Chapter 1 at room 2; the menu's WORKBENCH row returns to the hub.
- A shortened test game with one easy room per chapter: hub, Chapter 3 in 3D, hub, Chapter 4 in 3D, hub; progress
  saved; rc 0, validation_messages 0.
- Chapter 2 (r21) shows the Workbench 2 artwork.

## Measured

Change of look while running: 29 ms to look 2, 10 ms to look 3, 27 ms to look 4 (a timed copy of the build).

Frames per second, 8 seconds each:

| What | fps |
|---|---|
| Chapter 1 room with the artwork | 33.7 |
| Hub, look 1 | 36.0 |
| Hub, look 3 | 38.9 |
| r12 flat, looks 1 / 2 / 3 / 4 | 36.5 / 39.2 / 41.3 / 28.4 |
| r12 in 3D, look 3 | 39.8 |
| r12 in 3D, look 4 | 21.4 |

## Found

Looks 2 and 3 fill only two thirds of the screen height: their 640x512 picture is scaled in whole steps only, and
twice the size does not fit 768 lines. Look 1 (three times 256 lines) and look 4 (fitted) fill the height. Not fixed.

Not tested: a real graphics driver, a physical keyboard, saving to the hard disk, and the full chapters played from
start to end.
