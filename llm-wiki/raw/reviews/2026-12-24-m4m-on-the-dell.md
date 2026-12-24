# M4m on the Dell: full height, 3D hub, two-clone room and rewind

> Source: the Kitty Claude Code session, 2026-12-24; captures and logs in build/m4m-dell (gitignored)
> Collected: 2026-12-24
> Published: 2026-12-24

Build: main at 5033cd9 (code of cecdda5). Full screen, 1366x768, drawn by the processor: llvmpipe
(LLVM 20.1.0, 256 bits). No graphics driver was used. The game binary was compared object by object with a build
from a fresh clone: equal.

## Passed

- `t-session`, with the rewind-after-JOIN tests: checks=174 fails=0, and all 19 hashes equal to Linux.
- The recorded solution of r34 replays to 0e3b2c9bb5a6af8b, the committed hash.
- The 3D hub in looks 1 to 4: closed chapters dark, finished ones with a green roof.
- r34 played with injected keys, from the hub: two recordings, both marks turn green, the gate opens, room won,
  progress saved (f007fff), back in the hub with Chapter 4 open. validation_messages 0, rc 0.
- Looks 2 and 3 now fill the 768 lines (r21 and r34 captured).

## Measured

Frames per second, one run of 8 seconds each:

| What | fps | M4l build, earlier the same day |
|---|---|---|
| Hub, look 1 | 31.4 | 36.0 (flat hub) |
| Hub, look 2 | 33.7 | |
| Hub, look 3 | 31.7 | 38.9 (flat hub) |
| Hub, look 4 | 20.9 | |
| r12 flat, look 2 / 3 | 35.2 / 33.5 | 39.2 / 41.3 |
| r12 in 3D, look 3 / 4 | 32.3 / 21.3 | 39.8 / 21.4 |
| r34 in 3D, look 3 | 32.5 | |

Looks 2 and 3 are slower than before; they now cover more of the screen. Look 4 did not change.

## Found: stale test programs

The first `t-session` sent to the Dell failed 63 of 174 checks. Its `input.o` dated from 2026-12-14: the AROS test
objects did not depend on the headers, so `make` kept it, and the lint cannot see that. The game was not affected.
A fresh build passed. The Makefile now rebuilds the AROS test objects when a header changes.

`Wait 10 TICKS` returns 20 on the Dell; the job goes on but ends as FAIL. Use whole seconds.

Not tested: a real graphics driver, a physical keyboard, the feel of the arrow keys in 3D, rewind in play (it has no
key yet), and the full chapters from start to end.
