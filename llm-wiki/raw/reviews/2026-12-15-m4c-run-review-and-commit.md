# M4c: the Harness2 run, the review fixes, and the commit

> Source: build/m4c-run (status, census), the review in build/m4c-verify, and git in the Kitty
> session, 2026-12-15
> Collected: 2026-12-15
> Published: 2026-12-15

The run ended at the Harness2 limit (`h2run: timed out, 171 messages`; h2dispatch `h2run exit 5`)
after its gates and before `build/m4c/report.md` was written. Its census:
`CENSUS chain ok gates=12 pass=11 fails=1 blocked=0`. The FAIL was S-hash:
`five suites identical; t-session changed by D130`. Besides the replaced and new cases, three
existing t-session hashes changed: `join_spawn` (60dce9711af4d61d -> d54d2cab4cae403d),
`forkhash` (8d3ce2782fc05c03 -> c28770a55e4eb3a3), `join_limits`
(e2c7b3c05bb0ceb0 -> 3d85ea0e60a1c2ee). The review applied only the D130 sim change to the base
(`d12a76b`) and got exactly those three new hashes, so the change is D130's effect (those cases
run in r43, where clones now enter the gate), and the prompt's S-hash exception was too narrow.

Other gate lines from the run: `S-rooms PASS CENSUS rooms pass=45 fails=0 blocked=0`;
`S-solver PASS ... min_ticks=130 min_verbs=2 min_forks=1 par_ticks=130 par_verbs=1 ... status=PASS`;
`S-replay PASS r01-r12: both kitty-hash --verbs and kitty-hash --session give the solver's hash;
ok=12 bad=0`; `S-canfail PASS ... plants caught=5 of 5`; `S-aros PASS AROS-M2 PASS AROS-M3A PASS
AROS-M4A PASS`; `S-v4a PASS Audit complete: 0 error(s), 0 warning(s)`.

Review findings, fixed before the commit:
1. r43's PAR said 1 verb commit; the solution needs 2 (`FORK_VERB_COMMITS = 2`,
   V_FORK_COMMIT + V_JOIN_WAIT), and every other room's PAR verbs equals its solver minimum. The
   room now reads `PAR 130 2 1`.
2. `tests/m2/gen_replays.sh` (and the AROS run script `tests/m2/gen_run_m2.sh`) replayed every
   room with `--verbs`; for r43 that gave `hash=a54cca02a47eded8 ticks=130 win=0`, a timeline
   that is never won. Both now use `--session` for a room with a `GATE ... forkjoin` line; the
   session replay gives `hash=31f3cd4ca0b63db7 ticks=121 win=1`.
3. The forkjoin-room test in check.sh matched the word anywhere in the file; it now matches a
   GATE line only.

Noted, not changed: the solver offers the fork edge only from a cell next to the forkjoin gate,
with a thread of at most 4 macro moves (`FORK_THREAD_MACROS = 4`), while the session lets the
player fork anywhere in the room; r43's minimum is the minimum under those limits.

Gates re-run on main with the fixes: make test rc 0, test-ubsan rc 0, kitty-lint rc 0,
`t-session checks=44 fails=0`, `CENSUS rooms pass=45 fails=0 blocked=0`, r43 `status=PASS`,
`AROS-M2 PASS`, `AROS-M3A PASS`, `AROS-M4A PASS`; the 14 existing replays unchanged, and two
regenerations byte-identical.

Commits on main: `dd43462` ("M4c: forkjoin gate fix, solver FORK/JOIN edges, kitty-hash
--session"), then `161f5cf` (r43's corpus files from `make replays`, `corpus r43_forkjoin
ticks=130 hash=31f3cd4ca0b63db7`, stamped with dd43462). Not pushed.
