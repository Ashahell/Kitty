# M1 implementation status

> Sources: M2 AROS dispatch prompt, 2026-12-09; M1 host implementation session record, 2026-12-09; M1 wrap-up operational findings, 2026-12-09; The AROS v1 cross-toolchain is on this host, 2026-12-09; The M1 AROS cross-check became a repo gate, 2026-12-09; M1 line budgets, and proof the cross-check can fail, 2026-12-09; M1 review fixes, 2026-12-09; Engine design rev 5, 2026-10-30; GDD v2, 2026-10-28
> Raw: [M2 AROS prompt](../../raw/dispatch/2026-12-09-m2-aros-prompt.md); [M1 review fixes](../../raw/reviews/2026-12-09-m1-review-fixes.md); [M1 host implementation session record](../../raw/process/2026-12-09-m1-host-implementation.md); [M1 wrap-up operational findings](../../raw/process/2026-12-09-m1-wrap-operational-2.md); [The AROS v1 cross-toolchain is on this host](../../raw/process/2026-12-09-aros-v1-toolchain-located-2.md); [The M1 AROS cross-check became a repo gate](../../raw/process/2026-12-09-m1-aros-crosscheck-script-2.md); [M1 line budgets, and proof the cross-check can fail](../../raw/process/2026-12-09-m1-budgets-and-crosscheck-can-fail-2.md); [Engine design rev 5](../../raw/engine-design/2026-10-30-engine-design-rev5.md); [GDD v2](../../raw/game-design/2026-10-28-gdd-v2.md)
> Updated: 2026-12-09

## Overview

M1's host-only half is committed (`2b8f2f8`, 2026-12-09): the deterministic core
(`sim/`, `snapshot/`, `input/`, `level/`), the host tools (`kitty-cc`, `kitty-solve`,
`kitty-hash`), 12 greybox rooms with their known-bad fixtures, and the H1/H2/H3 gates.
The AROS half — M1 unchanged on the guest, with the replay suite producing identical state
hashes on both platforms (H7 hash-equality) — is **M2, next**.

> **Status: Outdated** (2026-12-09)
> Before M1 landed, this page's status lived in [M0 implementation status](m0-implementation.md);
> M1 is its own page from here.

## What the gates say

- `make test` rc=0; the new binaries are t-sim (62 checks), t-snapshot (22), t-input (42) and
  t-level (134 checks, which runs the compiler, solver and replay gates in-process).
- `make test-ubsan` rc=0 (t-modplay and t-sim under `-fsanitize=undefined -fno-sanitize-recover`).
- `kitty-lint src` rc=0 on the 7 pinned rules; no rule was added or weakened.
- `make linux` and `make linux-debug` rc=0.
- `tests/rooms/check.sh` prints `CENSUS rooms pass=41 fails=0 blocked=0` and `ROOMS PASS`:
  12 rooms × (solve + replay round-trip + flipped-bit known-bad), the walled-goal and cheese
  known-bads, the design's three negative rooms with their exact Guru lines, and a CRC-32C
  self-load check per room.

## Greybox rules the human gate still has to tune

STARVE_MAX 2500 ticks, JUMP_TICKS 16, patrol dwell = period/8, semaphore permits spent on
enter, a claimed mutex stays open, requester Cancel seals its linked cell, and FORBID is a
hold: releasing fire unfreezes the tasks. The M1 milestone carries a human gate (three
unassisted players) that has not run.

## Design deltas taken to make the gates runnable

Each is recorded in the session record; the shortest form:

- `Buf` now lives in `sim_types.h` (§3.2's buffer type moved down so `sim/serialize` can see
  it without including render's header), and `i32`/`i64` aliases were added.
- The §3.1 function list is a floor: `sim_wall_at/set`, `sim_clone_spawn/feed`,
  `snap_ring_init`/`snap_log_input`/`snap_fork_*`/`snap_discard_recordings_after` and
  `lv_world_from_room` were added, all marked M1 in the header.
- `SnapRing` grew storage pointers (the §3.1 two-field struct is the facade) over a
  session-owned `SnapStore`. `World` stays byte-exact at 10296 B and `ForkRec` at 1000 B.
- The room grammar's `kind` production gained `block`, and `speed=` is ticks per cell
  (`period = 2 * dist * speed`, dwell `period/8` at each sweep extreme).

## Operational notes (wrap-up, 2026-12-09)

- **The host has no git identity.** The first commit failed with `Author identity unknown`; the
  repo now carries `user.name`/`user.email` locally, matching the upstream history. A dispatch
  that commits must set or rely on it.
- **The wiki evidence checker's 19 suspects are a known false-positive shape** — every one is a
  sentence whose high-signal literal was a backticked identifier the checker strips, so it never
  matches its raw. The pre-existing articles show the same shape; 0 evidence errors, 0
  unreferenced raws. Lint was logged, nothing rewritten.
- **The AROS v1 cross-toolchain IS on this host** — in the Opencode build tree, not the
  Vulkan4Aros one (see the AROS cross-compile section below). The earlier "absent" claim in this
  page's first draft was a search-depth mistake and is superseded.
- **State:** `main` at `6099fa5` plus the toolchain-discovery wiki work, tree clean, pushed.
  M2 is next.

## AROS cross-compile of the M1 modules (verified 2026-12-09)

- Toolchain: `/home/miller/Work/Opencode/build/sdk/tools/crosstools` — `x86_64-aros-gcc`/`g++`
  **10.5.0** (gnu family, with `collect-aros` and full binutils). Sysroot:
  `~/Work/projects/Vulkan4Aros/src/abi/v1/AROS/bin/pc-x86_64/AROS/Developer`.
  `aros_build_env.sh`'s v1 path (`src/abi/v1/toolchain-core-x86_64`) still does not exist, so a
  consumer exports `AROS_TOOLCHAIN`/`AROS_CXX`/`AROS_CC` explicitly.
- All four new modules compile with **0 warnings** under the M0b flag set plus `-fwrapv`; the
  only undefined symbols are `memcpy`/`memset` and the sim-family cross-references.
- A standalone link of the four objects with the plain driver passes the ELF gate:
  `Type: REL`, `OS/ABI: AROS`, `ABI Version: 1`, **0 UND GLOBAL**. The gate's stale-r12 counter
  reads 3 on that binary, but the sites are SDK dos-glue (`CallHook`, `DupFH`, `___showerror`) —
  the [S46] libcall-glue nuance; **all five of our objects are r12=0**.
- Still lane/owner work for M2: a full `make aros` needs the SDK at
  `$(VK4A)/src/abi/v1/sdk/Developer/include` (the `aros-precheck` realpath compare), which is
  the `sdk` provisioning stage's symlink set — and the repo rule forbids writing into the
  Vulkan4Aros `src/abi/v1/AROS*` tree, so the lane runner creates it. The guest-side proof
  (H7 hash equality, H2 on AROS) needs a boot grant.

## The cross-check is a repo gate (2026-12-09)

`tests/aros/m1-crosscheck.sh` (or `make m1-crosscheck`) keeps the verification above true for
every future host commit: it resolves the toolchain from `$AROS_CXX` or the Opencode crosstools,
compiles the four modules under the M0b warning set plus `-fwrapv`, links a small AROS main, and
gates compile / link / ELF / r12. It is env-only, writes nothing outside its output dir, and is
not part of `all`/`linux`/`tests`/`test`. Latest run: all four gates PASS, `make test` unchanged.

It was tested for the ability to fail (C23: "a check that cannot fail is not a check"): a
planted unused-variable in a `/tmp` copy of the tree makes `GATE compile FAIL` with the other
three gates `BLOCKED the compile gate failed` (`CROSSCHECK fails=1 blocked=3`, rc 1), and a
missing toolchain prints `GATE tools BLOCKED` (rc 2). A gate that did not run prints BLOCKED,
never FAIL — that fix came out of this test.

## Line budgets (2026-12-09)

Every M1 module is far inside the design's per-module LB: `sim/` 381 of 3.5k, `snapshot/` 147
of 1.2k, `input/` 63 of 1.2k, `level/` 94 of 1.2k, `tools/` 1041 of 2.0k (host, excluded from
the engine cap). Engine total 4293 lines against the 23k cap.

## Review fixes (2026-12-09)

A review of the M1 host work found five defects the gates did not cover, fixed in `160a89f`
(pushed to `main`) with a failing test first for each: the dense log never shifted once full,
a rewind did not truncate the abandoned future, one pass spent every semaphore permit, a
forkjoin gate with no clones was open (and its dead-clone check was unreachable), and an odd
patrol period overshot endpoint B. `RoomBin`'s padding is now an explicit field with its
layout pinned by static_asserts. All gates green after: `make test`, `make test-ubsan`,
`kitty-lint src`, `make linux`/`linux-debug`, rooms 41/0/0, `make m1-crosscheck`.

Left open as design questions: `input/` drops `PEV_AXIS` joystick events, and `V_SEMA_PASS`
spends a permit on top of the one spent on entering. `kitty-lint` matches comments and
substrings (`new ` hits L7, `constexpr` hits L3 in the sim directories).

## M2 handoff (2026-12-09)

The M2 dispatch prompt is written and pins `86f53cd`; it adds D98, the M1 review's testing rule, as a delta. See [M2 implementation status](m2-implementation.md).

## See Also

- [M2 implementation status](m2-implementation.md)

- [M0 implementation status](m0-implementation.md)
- [Determinism and snapshots](../engine/determinism-and-snapshots.md)
- [Room format](../engine/room-format.md)
- [Verification and CI plan](verification-and-ci.md)
- [opencode dispatch lessons](opencode-dispatch-lessons.md)