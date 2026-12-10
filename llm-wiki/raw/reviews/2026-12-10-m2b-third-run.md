# M2b third run: the lane boots; H2-AROS PASS, H7 FAIL on 12 level.replay cases

> Source: OpenCode's report (`build/m2/report.md`, kept as `build/m2/report.run3.md`), its gate
> logs and boot evidence, and the owner's review, Kitty M2b session, 2026-12-10
> Collected: 2026-12-10
> Published: 2026-12-10

# Census

    GATE S0.pin PASS GATE S0.pin PASS head=8dd6a85549fcbdee0ee3b53e6bd1d883f52e19ac tree=dc8d1e358f6ba322c5975f2a8e5a01b21bc38c1e
    GATE S-host PASS CENSUS host fails=0
    GATE S-rooms PASS ROOMS PASS
    GATE S-limits PASS CENSUS limits canfail=11/11 fails=0
    GATE S-replays PASS CENSUS replays fails=0
    GATE S-cross PASS CROSSCHECK PASS
    GATE S-aros-m2 PASS AROS-M2 PASS
    GATE S-runner PASS CENSUS runner fails=0
    GATE S-h7.self PASS CENSUS h7-self fails=0
    GATE H7 FAIL CENSUS h7 pass=50 fails=12 blocked=0
    GATE H2-AROS PASS GATE H2-AROS.flipped-bit PASS the guest MISMATCHed the flipped log (rc=1)

`CENSUS chain ok gates=11 pass=10 fails=1 blocked=0`. No commit; HEAD stays `8dd6a85`.

# Boots (ledger lines 4-6, `BOOTS GRANTED: 6`)

    2026-12-10T13:03:54+01:00 l0025 M2 diskless guest: deploy, prelude, run_m2 harness
    2026-12-10T13:15:20+01:00 l0025 M2 diskless guest: deploy, prelude, run_m2 harness
    2026-12-10T13:37:25+01:00 l0025 M2 diskless guest: deploy, prelude, run_m2 harness

- Before boot 4 a launch was refused, no boot spent: OpenCode had refreshed
  `build/m2/baseline.done`, so D41 read `ledger mismatch: 0 non-empty boot records, 3 ledger
  lines`. It set the counting horizon to `2026-12-10T11:08:00+01:00`.
- Boot 4: `lane_run: guest agent answered after 36 s`, then `prelude failed at line 1: Assign
  LIBS: ADD AROS:Libs` (`Can't find AROS:Libs`). The Live CD has no `AROS:` assign; the diskless
  prelude now drops `AROS:` lines as well as `DH1:`.
- Boot 5: agent 31 s; the harness ran, but `t-level` read `checks=15 fails=14`: it opens
  `tests/rooms/<room>.room` by a repo-relative path. The package now carries the rooms and
  `run_m2.aros` changes to `RAM:kitty`.
- Boot 6: agent 31 s; `lane_run: put 54 files to RAM:kitty`; `Execute RAM:kitty/run_m2.aros ->
  rc=0 (5693 ms)`; `t-level checks=75 fails=0`.

# H2-AROS

Boot 6's guest output (`build/m2/boot6/hash_kitty-hash.txt`) holds 14 `kitty-hash: MATCH` lines
and `kitty-hash: MISMATCH want=8b23ab80dfe42602 got=3c0f586972429291` for the flipped log.
`CENSUS h2-aros entries=14 fails=0`. The log file `build/m2/logs/H2-AROS.out` is garbled (lines
out of order, one cut to `OS.r04_patrol PASS`).

# H7

`GATE H7.level.replay.r01_corridor FAIL present on one side only (linux=e6711bc6e9380948 aros=none)`
and 11 more `level.replay.*` lines like it. `tests/t-level.cpp:108` writes its solver log to
`build/tests/t-level.replay.log`; under `RAM:kitty` that directory does not exist, so the
round-trip loop `continue`s for every room with no FAIL line (guest `checks=75`, host
`checks=135`). The other 50 H7 cases pass.

# Owner decision

One more boot: `BOOTS GRANTED: 7`, seventh addendum. Create `build/tests` under `RAM:kitty`
before `t-level` runs, fix the garbled `H2-AROS.out`, prove with `--dry-boot`, boot once, re-run
H7 and H2-AROS. `tests/t-level.cpp` stays unchanged; its silent `continue` is to be reported as a
finding. OpenCode was re-dispatched (plain `opencode run`).
