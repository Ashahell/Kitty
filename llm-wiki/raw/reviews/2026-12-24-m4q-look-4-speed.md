# M4q: look 4 draws faster, the same picture

> Source: the Kitty Claude Code session, 2026-12-24
> Collected: 2026-12-24
> Published: 2026-12-24

The handoff listed the speed of look 4 as next. The owner approved the two changes below and kept the smooth
enlargement.

## Where the time went

`r12` in 3D, in a 960x768 window, lavapipe with 4 threads and AVX only, on the owner's PC. Look 4 took 1.25 ms a frame,
look 3 0.55 ms. Switching parts off, one at a time:

| Part | ms a frame |
|---|---|
| Linear enlargement to the window, over nearest | 0.33 |
| sRGB to linear for the palette, tint and fog, per pixel | 0.2 |
| Linear to sRGB of the finished colour, per pixel | 0.14 |
| Copy of every frame back to memory | 0.04 |

Fog and the point lights cost almost nothing in this room. In the test scene of December they cost much more on the
Dell ([ladder](2026-12-18-l4-cut-ladder-on-the-dell.md)).

## Decisions

- D289: `update_ubo` converts the palette (`UboData::pal_lin`, at 768; the block is now 1280 bytes) and the fog colour to
  linear light once a frame; FS_lit reads them converted. The lights' `pow(x, 4)` is two multiplications.
- D290: a frame is copied back to memory only in a run with `--dump` (`r_set_readback`).
- Kept: the linear enlargement (the art bible asks for it) and the final sRGB conversion (no cheaper way found that
  gives the same picture).

## Checked

- Old and new pictures, three frames each: look 4 in all 23 rooms and the test scene in looks 1, 2, 3 and the first two
  cuts are equal. The test scene in look 4 differs in one byte of 1310720, by 1.
- Time, six alternating pairs: median 1.32 ms before, 1.05 ms after, about 20% less. Single runs vary by up to 0.25 ms.
- All 9 project gates with the patch, AROS build and aros_lint included; hashes, frames and replays unchanged.
- The debug build with the validation layer: 0 messages, in a window, headless and with a dump.

## On the Dell: a crash at startup, from the build and not from M4q

`kitty --headless --frames 1`, sent from the incremental build in `build/aros-pkg`, did not return at 15:46 and 15:55;
the owner saw a Software Failure. The version before it, from a fresh clone, ran in between.

Reproduced in a local QEMU guest with the Dell's AROS build: Software Failure 0x80000003, PC 1, each time.

- Cause: `build/aros/obj/tools/solve.o` dated from 08:31. M4n (11:31) added the hint to `RoomSource`, which grew from
  0x1d20 to 0x1d40 bytes. `room_compile_file`, in solve.o, kept the old size on its stack; `room_parse_file` wrote the
  new one over the return address. The game calls it at startup for the hub's room.
- M4q is not the cause: each half of it, and the whole built from scratch, ran in the guest.
- Any incremental AROS build since M4n could have this. The gates build from scratch and cannot see it.
- Fix: the Makefile rebuilds the parsers and the solver of the game, on AROS and Linux, when a header changes. The
  incremental build is now byte for byte equal to a fresh one.
- Afterwards in the guest: one frame, 31 frames of `r12` in look 4 with the same picture as the old version, and 3
  seconds on screen; rc 0. All 9 gates pass again.

## Measured on the Dell

After a restart, with the fixed build: `r12` in 3D, full screen 1366x768, llvmpipe LLVM 20.1.0, 8 seconds a run, old
(c919063) and new in turn. Every run rc 0, validation_messages 0.

| Look | Old, fps | New, fps |
|---|---|---|
| 4 | 19.6, 21.4, 21.4 | 24.9, 24.9, 24.9 |
| 3 | 29.2, 32.3 | 32.9, 33.0 |

The first run of each batch, an old one, was slower than the ones after it. Without it: look 4 from 21.4 to 24.9 fps,
14% less time a frame; look 3 from 32.3 to 33.0. One picture of `r12` in look 4 is equal, old and new.

`kitty` and `FS_lit.spv` must be sent together: an old one with a
new one gives wrong colours. `--bench` no longer includes the copy, so its numbers are not comparable with older ones.
