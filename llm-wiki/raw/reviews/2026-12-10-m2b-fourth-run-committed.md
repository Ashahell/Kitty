# M2b fourth run: all 11 gates PASS on AROS; reviewed, fixed and committed as b5fc658

> Source: OpenCode's report (`build/m2/report.md`), its gate logs, boot 7's guest evidence, the
> owner's review and git output, Kitty M2b session, 2026-12-10
> Collected: 2026-12-10
> Published: 2026-12-10

# Run

`BOOTS GRANTED: 7`; one boot, ledger line 7:

    2026-12-10T14:25:01+01:00 l0025 M2 diskless guest: deploy, prelude, run_m2 harness

    GATE H7 PASS GATE H7 PASS
    GATE H2-AROS PASS GATE H2-AROS PASS

All 11 gates PASS (S0.pin, S-host, S-rooms, S-limits, S-replays, S-cross, S-aros-m2, S-runner,
S-h7.self, H7, H2-AROS). `CENSUS h7 pass=62 fails=0 blocked=0`; `CENSUS h2-aros entries=14
fails=0`. The guest's `t-level checks=135 fails=0`, `t-sim checks=96 fails=0`, `t-snapshot
checks=44 fails=0`, `t-input checks=60 fails=0`.

- The harness creates `RAM:kitty/build/tests` before `t-level` (IF-guarded MakeDir), so the 12
  `level.replay.*` hashes exist on the guest.
- The garbled `H2-AROS.out` was two writers on one file: `gate.sh` redirected the gate's stdout
  into it while `s_h2_aros.sh` also wrote it.

# Owner review

- The owner re-ran the host tests and compared their HASH lines with boot 7's guest output:
  46 lines, identical. Boot 7's `hash_kitty-hash.txt`: 14 `kitty-hash: MATCH`, 1 `MISMATCH`.
- Six fixes before the commit: stale `build/m0b23` refusal messages; `run_one()` and its helpers
  `shot`, `serial_lines`, `faulted_since` and the `GRACE` and `MON` settings removed (unused); no
  `/tmp` fallback in `h7_compare.sh`; a failed package sha256 stops the runner; the flip described
  as one bit 8 bytes from the end; `build/tests` made by the harness only. Then a dry boot passed
  (7 sha256 lines, no lane boot record written) and `h7_compare.sh` read `H7 PASS` on the self
  pair and `CENSUS h7 pass=49 fails=1 blocked=0` on the plant.
- Open for the owner: `tests/t-level.cpp:108` `continue`s silently when its replay log cannot be
  written.

# Commit, push, merge

- `b5fc658` "M2b: diskless lane runner, generated guest harness, H7 and H2-AROS pass on AROS"
  (`tests/aros/lane_run.sh`, `tests/aros/run_m2.aros`, `tests/m2/gen_replays.sh`,
  `tests/m2/h7_compare.sh`, new `tests/m2/gen_run_m2.sh`). Pushed: `8dd6a85..b5fc658  main -> main`.
- The wiki branch merged: `49b746e` "Merge wiki: M2a commit, AROS update, diskless lane, kernel
  __cli fix, M2b runs, push records". Pushed: `b5fc658..49b746e  main -> main`. It carried the two
  unpushed branch commits `06d3c14` and `ad5a7a1`.
- `wiki-m2a-commit` deleted: `Deleted branch wiki-m2a-commit (was ad5a7a1).` and
  `- [deleted]         wiki-m2a-commit` on origin.
