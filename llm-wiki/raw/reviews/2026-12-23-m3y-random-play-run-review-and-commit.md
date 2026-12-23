# M3y random play (t-fuzz): run, review and commit

> Source: build/m3y-run (gates/census.txt, report.md, changes.patch, fixed.patch) and the review in the Kitty session, 2026-12-23
> Collected: 2026-12-23
> Published: 2026-12-23

The local `basalt/qwen4` ended by itself in under 20 minutes. Its patch (`Makefile`, `tests/t-fuzz.cpp`)
passed all 10 gates, the round's own gate included.

## Two bugs found in review, fixed before the commit

1. **A play did not always repeat alone.** The change "repeat one line" moved the rest of the log one place
   too few: it overwrote the next line and left the last line stale, from the play before. In r04_patrol the
   300 plays won 53 times in one run and 52 times when played one by one.
2. **`--play K` with K at or above `--plays` played nothing and printed PASS.** It now plays K; a run without
   any check fails.

The round's gate now compares 300 single plays with one run in three rooms, and plays one beyond `--plays`.
It fails on the delivered patch and passes on the fixed one.

## Results of the fixed version

- All 10 gates pass on `fc97412`. The gate's five broken copies of the code are all caught.
- 20,000 plays of each of the 22 rooms: no failure. Shorter wins: r04_patrol in 99 lines (log 101),
  r26_clone_lock in 125 (log 126). The prototype's 95 lines for r04_patrol came from its own generator.
- Plays in which a clone has joined skip the rewind check, because of the known defect (rewind after a JOIN).
