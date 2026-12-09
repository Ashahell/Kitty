# M1 line budgets, and proof the cross-check can fail

> Source: OpenCode session in `~/Work/Kitty/repo`, 2026-12-09
> Collected: 2026-12-09
> Published: 2026-12-09

# M1 modules against the design's per-module line budgets (§4, LB column)

| Module | Lines | LB |
|---|---|---|
| `sim/` | 381 | 3.5k |
| `snapshot/` | 147 | 1.2k |
| `input/` | 63 | 1.2k |
| `level/` | 94 | 1.2k |
| `tools/` (host, excluded from the engine cap) | 1041 | 2.0k |
| engine total (excl. `tools/`) | 4293 | 23k |

Every M1 module is far inside its budget; the engine total is 4293 lines against the 23k cap
(the M0 half is included in that total). The shared header `src/include/sim_types.h` is counted
in the engine total, not in `sim/`.

# The cross-check gate was fixed and then proven able to fail

`tests/aros/m1-crosscheck.sh` had two defects found by testing it, both fixed in this session:

1. A gate that did not run printed `FAIL` instead of `BLOCKED` (C23 keeps the states distinct),
   and the census line counted only `fails`. The `gate()` helper now has a `blocked` counter and
   the skip branch says `BLOCKED the compile gate failed`.
2. The missing-toolchain branch exits 2 with `GATE tools BLOCKED`.

Verified paths (all three, on the fixed script):

- **clean**: `GATE compile PASS`, `GATE link PASS`, `GATE elf PASS`, `GATE r12 PASS`,
  `CROSSCHECK fails=0 blocked=0`, rc 0.
- **planted warning** (a copy of the tree with an unused local in `sim/tick`, compiled through
  a redirected `REPO`): `GATE compile FAIL`, three gates `BLOCKED the compile gate failed`,
  `CROSSCHECK fails=1 blocked=3`, rc 1.
- **missing toolchain** (`AROS_CXX=/nonexistent/…`): `GATE tools BLOCKED`, rc 2.

The plant never entered the repo: the copy lives in `/tmp`, and the gate writes only into its
`KITTY_CROSS_OUT` directory.

# Host gates unchanged

`make test` (all binaries rc=0), `kitty-lint src` (0 hits) and `tests/rooms/check.sh`
(`ROOMS PASS`) re-run after the script change: no regression.