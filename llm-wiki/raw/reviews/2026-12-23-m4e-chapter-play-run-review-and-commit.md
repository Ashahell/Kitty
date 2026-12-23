# M4e chapter play: run, review and commit

> Source: the Kitty Claude Code session, 2026-12-23; build/m4e-run (gitignored)
> Collected: 2026-12-23
> Published: 2026-12-23

## The run

`basalt/qwen4`, pinned to `cd57cea`, about 10 minutes. D249 to D252 complete, 9 files. Its patch passed
all 10 gates, the round's own included.

## Review fixes

- `room_next` ignored a room file that could no longer be read during play: the old room started again
  under the next room's number. It now logs `room_refused` and the chapter stops.
- `room_parse_file` never reset its line counter, so error lines were wrong after the first file of a
  process. An older defect, named in the run's report.

## Checks

- With the fixes: `CENSUS gates=10 pass=10 fails=0 blocked=0`.
- All twelve ch1 rooms played in one go, r01 to r12, with injected keys in the windowed loop (SDL
  offscreen, lavapipe): two runs, both `chapter_end name=ch1 rooms=12`, `validation_messages=0`.
- A room file moved away during play stops the chapter with `room_refused`.
- Not tested: a physical keyboard; chapter play on AROS.

## Not in this round

Saving progress, and entering chapters from the hub.
