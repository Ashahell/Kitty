# Kitty main pushed at edf751b: the t-level skip fix and the M2b wiki record

> Source: git output and test runs in the Kitty M2b session, 2026-12-10
> Collected: 2026-12-10
> Published: 2026-12-10

On the owner's request `main` was pushed: `49b746e..edf751b  main -> main`. It carried:

- `c4ee8a9` "Wiki: M2b passes; committed b5fc658; wiki branch merged as 49b746e".
- `edf751b` "t-level: a known-good room that fails to compile, solve, log or load is a FAIL, not
  a skip". In `tests/t-level.cpp` the four `continue`s on known-good rooms (compile, solve,
  `solve_room_log`, load for the replay) now report a failed check first: "a known-good room
  compiles", "the solver runs on a known-good room", "the solver writes a replayable log", "the
  solved room loads for its replay".

Checks before the commit: `make test` rc 0; `t-level checks=183 fails=0` (was 135), its HASH
lines identical to boot 7's guest output; run from a directory with `tests/` but no
`build/tests`, `t-level checks=111 fails=12`, `FAIL t-level`, exit 1, no `level.replay` HASH
lines; `make aros-m2` `AROS-M2 PASS`.

Recorded at once; this record comes after the push.
