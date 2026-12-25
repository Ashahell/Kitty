# M5j: Fred, the first disk, and one Kathy (2026-12-25)

> Source: Kitty Claude Code session, 2026-12-25
> Collected: 2026-12-25
> Published: 2026-12-25

Decisions: [Fred in the hub, and one Kathy](../project/2026-12-25-fred-and-kathys-hair.md). Not committed when written.

- **Kathy:** long hair and wider shoulders in all four pictures (`tools/art/splash_l1.py`, `splash_eras.py`; splash and menu
  repacked) and long hair on her 3D figure.
- **D313, Fred in the hub:** he stands at 4,7 beside a dock with water, an empty chair and his box of disks. She cannot walk through
  him; FIRE from a neighbouring cell talks to him. At 3,7 he hid her when she stood at the well.
  (Since M5k he is on the village's quay.)
- **D314, the floppy:** a room file may have one `DISK x,y` line after SPAWN. It is not in the RoomBin, so replays and hashes stay.
  Boing! lies in r11 at 12,4, off the way to the exit. Found: bit 0 of `stripes` in the save, written at once. Only the flat
  rooms draw it so far; a floppy in a 3D room would be invisible.
- **D315, his talk:** the parts `fred` (no disk yet) and `disk1` in `core_awakening.story`, with the picture `fred`
  (`data/fred`, made by `tools/art/fred.py`), one per era.
  The owner found the arm with the box anatomically wrong, and the first redrawing still odd; the owner's idea was a small table.
  Now the box stands on a table beside him with his hand on it, both arms come from the shoulders and are equally thick, and his
  tail is on the other side. The owner approved this drawing (2026-12-25: "Arms look right").
- **D316, Boing!:** `src/disk/boing.cpp` in place of the old toy: arrows push, FIRE kicks, catch ten floppies. Won: bit 0 of
  `authors`; after that Fred starts it without talking. WORKBENCH in the menu leaves it.

## Checks

- Nine gates on the patch: eight pass. `hashes` compares with the last commit and names the four old splash pictures, which
  were redrawn on purpose; against the renewed `hash_lines.txt` nothing is gone. It should pass once this is committed.
- `t-palcheck` pinned 1901 orange pixels in the old Chapter 1 picture; the new one has 1894, counted from the file itself.
- Live gates m4g to m4l, m4n to m4p, m5g and the new m5j pass (git-ignored, only on this machine). m4l's reference pictures c3, hub, iso and menu were renewed;
  they differed only at Kathy's hair and shoulders and at Fred's dock.
- New tests: `t-boing`, Fred's cell in `t-hub`, the DISK line in `t-level`, `bad_disk_on_wall.room`.
- Not tested: the Dell; Boing! by a human hand (a fixed pattern of kicks wins it in about 18 seconds). Boing! has no sound of its own.
