# M5z: Level Seven's floppy, and Frederick's shelf

> Source: this session, 2026-12-27, after the owner: "Kathy never found a floppy at level 7. Also, when we win Boing! it just restarts again"
> Collected: 2026-12-27
> Published: Unknown

- The owner's run of [M5y](2026-12-26-m5y-digging-boss-in-room-12.md): the digging boss won from the chapter at the first try with eight of nine lives, by six
  hits, 61 s on the level's clock. Then Boing! twice, in 27 and 26 s.
- **Boing!'s restart, the cause:** FIRE kicks the ball and also left the win screen, and beside Frederick it started Boing! at once (D334). Somebody who still
  kicked went straight through both.
- **D351:**
  - The win screen of Boing! stays at least 1.2 s; FIRE does nothing before that.
  - Frederick shows a shelf: Boing! (FF 1121), Digging (FF 1122), back to the village. Up and down choose, FIRE starts. A disk that is not found yet says where it is.
    This replaces D334's start at once.
  - The first win over Level Seven leaves its floppy, shown on the win screen and saved with the win (disk 2 in `stripes`). Who had already won room 12
    gets it on entering the village. Brought to Frederick, he has a page about it, then starts it. It holds all seven digging levels.
  - The numbers go on where the real library ended (1120), as with Boing!.
- Not there: the digging game does not remember which level she reached; leaving it means starting at level 1.
- Checks: `tests/t-menu.cpp` (the shelf), live gates M5j (the page, the shelf, out by the menu) and M5q (the floppy after the win).
  Nine gates 9 of 9; live gates M4g to M4l, M4n, M4o, M4p, M5g, M5j, M5q pass; M4m not run. Builds for AROS, aros_lint 0 ERR; not run there or on the Dell.
