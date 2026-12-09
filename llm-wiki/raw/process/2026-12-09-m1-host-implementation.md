# M1 host implementation session record

> Source: OpenCode session in `~/Work/Kitty/repo`, 2026-12-09
> Collected: 2026-12-09
> Published: 2026-12-09

# What landed

M1's host-only half (engine design rev 5 §12: `sim/`, `snapshot/`, `input/`, `level/` + `tools/`
cc/solve/hash, greybox rooms, Linux golden replays; gates H1, H2 Linux side, H3). The AROS half
is M2. All work is on `main` at commit `9d47c9d5` (this record's commit), tree clean.

## Modules

| Module | File | Lines |
|---|---|---|
| shared types | `src/include/sim_types.h` | 404 |
| sim core | `src/sim/sim.cpp` | 381 |
| snapshot | `src/snapshot/snapshot.cpp` | 147 |
| input | `src/input/input.cpp` | 63 |
| level | `src/level/level.cpp` | 94 |
| room parser (tools) | `tools/room_parse.{h,cpp}` | 421 |
| kitty-cc | `tools/kitty-cc.cpp` | 55 |
| solver core + CLI | `tools/solve.{h,cpp}`, `tools/kitty-solve.cpp` | 429 |
| kitty-hash | `tools/kitty-hash.cpp` | 136 |

`src/include/modules.h` now includes `sim_types.h` for `Buf` (the §3.2 buffer type moved down so
`sim/serialize` can see it without including render's header).

## Gates (all green)

- `make test` rc=0: t-modplay, t-vkresult, t-tier, t-selftest, t-pacing, t-guru, t-rtfmt,
  t-sim (62 checks), t-snapshot (22), t-input (42), t-level (134).
- `make test-ubsan` rc=0: t-modplay and t-sim under `-fsanitize=undefined -fno-sanitize-recover`.
- `kitty-lint src` rc=0 (the 7 pinned rules; no new rule needed — the sim-family scopes were
  already in `tools/kitty-lint.rules`).
- `make linux` and `make linux-debug` rc=0 (one incidental fix: `INC_BENCH` must keep
  `-Isrc/render`, dropped by accident mid-session and restored).
- `tests/rooms/check.sh`: `CENSUS rooms pass=41 fails=0 blocked=0`, `ROOMS PASS`.

## Room solver minima (kitty-solve, budget 500000)

| room | min_ticks | min_verbs | par_ticks | par_verbs |
|---|---|---|---|---|
| r01_corridor | 40 | 0 | 56 | 0 |
| r02_detour | 56 | 0 | 64 | 0 |
| r03_block | 41 | 0 | 48 | 0 |
| r04_patrol | 101 | 0 | 112 | 0 |
| r05_two_patrols | 117 | 0 | 144 | 0 |
| r06_forbid | 128 | 1 | 144 | 1 |
| r07_sema | 40 | 0 | 48 | 0 |
| r08_sema_series | 56 | 0 | 64 | 0 |
| r09_mutex | 65 | 1 | 80 | 1 |
| r10_requester | 81 | 1 | 96 | 1 |
| r11_forbid_long | 129 | 1 | 160 | 1 |
| r12_mixed | 122 | 2 | 160 | 2 |

## Design deltas (each was needed to make a gate runnable; the §3.1 list is a floor,
not a ceiling)

1. `sim_types.h` defines `Buf` (§3.2's buffer type) instead of `modules.h`, and adds
   `i32`/`i64` aliases. Reason: `serialize` needs the complete type; sim/ must not include
   render's header.
2. Interface additions, all marked M1 in the header: `sim_wall_at`/`sim_wall_set`,
   `sim_clone_spawn`/`sim_clone_feed`, `snap_ring_init`/`snap_log_input`/`snap_fork_base`/
   `snap_fork_begin`/`snap_fork_put`/`snap_fork_end`/`snap_discard_recordings_after`,
   `lv_world_from_room`. Reason: the design's function list has no way to wire the ring
   storage, feed clone replays, or lay a room into a World.
3. `SnapRing` grew the storage pointers (§3.1's two-field struct is the facade); `SnapStore`
   owns the fixed arenas. World stays byte-exact at 10296 B and ForkRec at 1000 B (§5.5 budget).
4. Greybox rule constants chosen for M1 (the human gate tunes them): STARVE_MAX 2500,
   JUMP_TICKS 16, patrol dwell = period/8, semaphore permits are spent on enter, a claimed
   mutex stays open, requester Cancel seals its linked cell, and FORBID is a hold (releasing
   fire unfreezes).
5. Rooms: the EBNF's `kind` production gained `block` (the jump room needs a static obstacle),
   and `speed=` is ticks per cell, so `period = 2 * dist * speed`; the dwell at each sweep
   extreme is `period/8`.

## Known-bad inputs that the gates catch

- `tests/rooms-bad/bad_row_width.room` → `Software Failure. …:6: row width 3 != declared 4`
- `bad_row_count.room` → `…:7: row count 3 != declared 2`
- `bad_tile.room` → `…:6: illegal tile 'X' in row 1`
- `bad_walled_goal.room` → solver reports unsolvable (does not hang)
- `bad_cheese.room` → solver reports the verb-shortcut below PAR
- `bad_pos_on_wall.room` → `SPAWN not on floor`
- one flipped bit in a replay log's final record → kitty-hash MISMATCH (H2 known-bad)

## Observations for M2 (the AROS lane)

- The v1 AROS toolchain (`src/abi/v1/toolchain-core-x86_64`) is not present on the dev host;
  the cross-compile of the four new modules runs in the lane, as in M0b.
- `scripts/aros_audit.sh` on the Vulkan4Aros tree (read-only use) reports 4 errors and 2
  warnings: 4 reads of `AUXF_DEVICE` from `rom/filesys/console_handler/con_handler.c` and
  `workbench/fs/aux_handler/aux_handler.c`, plus 2 warnings for missing host ICD objects at
  `/home/miller/cts/host_icd_build/obj`. None of them touches the loader/ICD path the engine
  uses; the M0b lane built and ran from this same tree. Worth a lane note before M2's
  cross-build.

## Mistakes made and fixed in this session (recorded so the next round does not repeat them)

- The puzzle design first assumed a sweeper on a corridor could be outrun or dodged by
  timing; with cell-exact collision and a one-tick position lag it cannot. Timing rooms need
  a *door band* the sweep guards, and the sweep must be slower than the player or dwell at
  its extremes (the dwell is what makes a window).
- The solver's verb macro initially dropped the gate index (`verb_commit(v, 0)`), so a room
  whose mutex is not gate[0] was reported unsolvable.
- `INC_BENCH` lost `-Isrc/render` during a Makefile edit and `make linux` failed until it was
  restored; the committed tree was fine.
- A bad edit removed an `else if` branch in `room_parse.cpp` and it took a compile to notice;
  every file was recompiled after each structural change from then on.