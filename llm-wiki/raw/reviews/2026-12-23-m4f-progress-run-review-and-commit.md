# M4f saved progress: run, review and commit

> Source: the Kitty Claude Code session, 2026-12-23; build/m4f-run (gitignored)
> Collected: 2026-12-23
> Published: 2026-12-23

## The run

`basalt/qwen4`, pinned to `4058581`, about 5 minutes. D253 and D254 complete, 5 files. Its patch passed
all 10 gates, the round's own included. The review found nothing to fix.

## Checks beyond the gates

- The real Chapter 1 played with injected keys (SDL offscreen, lavapipe), quitting after room 5 in one
  test and after room 9 in another: both resumed at the right room, and the chapter could be finished.
  After that it starts at r01 again.
- The first try at the room 5 test failed in r06: the test script's key timing was off. Corrected, it
  passed twice.
- The round's gate could hide a crash or a timeout; that was fixed later, and M4f still passes.

## Not tested in this round

Saving on AROS, and a physical keyboard.
