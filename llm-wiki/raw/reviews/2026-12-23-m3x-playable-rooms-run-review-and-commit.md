# M3x playable rooms: run, review and commit

> Source: build/m3x-run (gates/census.txt, report.md, changes.patch) and the review in the Kitty session, 2026-12-23
> Collected: 2026-12-23
> Published: 2026-12-23

Qwen (`nvidia/qwen/qwen4-35b-a3b`) ended by itself after about 1.5 hours of its 3. Its patch passed all 10
gates, the round's own gate included. Committed as `b052eed`; the launcher's `basalt/*` case is `ef54c31`.

## Review

- The code follows D237 to D240; the report names no departure.
- `t-roomview` has 218 checks. Six deliberately broken copies of `roomview.cpp` (seal bound, Kitty's death,
  recording id, held key, a write to the session's World, no clone lines) each failed it.
- D240 tried both ways: a clean run writes the baselines (rc 0); with a gate made to fail they stay as they
  were (rc 1).

## Found and fixed

R was not followed while the settings menu was open: R held, menu opened, R let go, menu closed, and the
next press of R did nothing. `main.cpp` now follows the key while paused and restarts only when not paused.
The round's gate got a live-key case for it: one `room_retry` line before the fix, two after.

After the fix all 10 gates pass. Not tried with a physical keyboard or on AROS.
