# M3e: cutscene player run, review fixes and commit

> Source: the Kitty session's review of the M3e Harness2 run, 2026-12-15
> Collected: 2026-12-15
> Published: 2026-12-15

## The run

The M3e Harness2 run (Step 5 preview, pinned at `5402a91`) exited 0 with its report written:
`CENSUS chain ok gates=12 pass=12 fails=0 blocked=0`. The Vulkan4AROS audit gate (S-v4a) ran by
absolute path inside the sandbox and passed: 0 errors, 0 warnings at `4ea8b682`.

Departures Opencode recorded:
- `.PHONY` gained `aros-m3e`.
- The parser enforces line order (`SEQ` first, then `ROOM`, `LOG`, `LEN`, cues), with its own
  refusal for each order mistake (a second ROOM, LOG before ROOM, LEN before LOG, SEQ late).
- The `seq_v0` log ends while Kitty is still walking, so the idle input after it is visible.
- S-hash strips the replays path line before comparing.

## Review fixes

1. The parser refused a cue on tick `LEN` (`ct >= len`), although the prompt only ruled out ticks
   past `LEN`. Now `if (ct > d.len) fail("cue tick above LEN")`. The fixture
   `bad_cue_at_len.kseq` became `bad_cue_above_len.kseq` (`CUE 601`), and a new check shows a cue
   on tick `LEN` fires on the last tick.
2. `seq_start` trusted its definition. A definition built in code with `len` 0 made `seq_skip`
   loop forever, and a cue tick going down blocked every later cue. `seq_start` now returns
   `bool` and refuses a definition outside the parser's limits (len 1..3000, log no longer than
   len, at most 64 cues, cue ticks 1..len and never going down, SUB 1..65535, LOOK 1..4, a known
   kind). A refused cutscene is marked done. `start_limits()` in `t-seq` covers 9 refusals.

## Checks

On a fresh worktree, then again on `main` with the patch applied:
- `make test`, `make test-ubsan` and `kitty-lint src` rc 0; `t-seq checks=133 fails=0`.
- HASH lines: `seq.play a8bddcf002aa46fa`, `seq.world 0337ed002c48f9a6`,
  `seq.skip a8bddcf002aa46fa`, `seq.late a8bddcf002aa46fa`, the same as in the run.
- `make linux` and `make linux-debug` rc 0, with 5 `seq_` symbols in `build/linux/kitty`.
- The 64 existing HASH lines (`t-sim`, `t-snapshot`, `t-input`, `t-level`, `t-flowfield`,
  `t-session`, `t-hub`) are identical to a clean build of `91fd4f5`.
- `CENSUS rooms pass=45 fails=0 blocked=0`, `ROOMS PASS`; `make replays` leaves the replay set
  unchanged.
- `make aros` rc 0 at `und=0 r12=0`; `AROS-M2`, `AROS-M3A`, `AROS-M4A`, `AROS-M3D`, `AROS-M3E`
  PASS.
- The 5 deliberate-bug plants still FAIL against the reviewed code.

Committed on `main` as `aaeff50`.
