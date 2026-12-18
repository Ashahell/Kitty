# M3m run, review and commit: the L4 cut ladder

> Source: Kitty session, Claude's review and completion of the M3m Opencode run, 2026-12-18
> Collected: 2026-12-18
> Published: 2026-12-18

## Opencode's run

Harness2 (Step 5 preview) at `d022fb3` stopped early on 2026-12-18 after 45 messages, about 80
minutes, on "Inference connection error while making inference request" while writing D181. It
wrote D179 (the three cut profiles and the Makefile's LOOK_BINS) and D180 (the BENCH line's new
fields, line buffer 1024 bytes), both correct. It wrote no D181, no D182, ran no gate and left no
census.

## Finished in review (owner: "Finish it here")

- D181: `cut_profiles()` in t-look, after every existing check: each cut parses, is level 4,
  equals L4 outside name, fx, light_points, base_w and base_h (the failure names the first other
  field that differs), fx is POOLS only, no fog, points 4/1/1, RES BASE 640x512/640x512/480x384,
  names ModernCut1..3. 24 new checks: `t-look checks=1058 fails=0`. No new HASH line.
- D182: `tests/perf/l4_ladder.sh` (host) and `tests/perf/l4_ladder.aros` (Dell, relative paths,
  no loops, `Echo "rc=$RC"` after each run). The host script also fails when the BENCH line lacks
  any of its fields.
- The three profiles got their missing final newline.

## Checks (worktree, then main; lavapipe only)

- make test, test-ubsan and kitty-lint rc 0; 72 HASH lines identical; ROOMS PASS; replays
  unchanged; make shaders linux linux-debug rc 0.
- Frames match the pins: L4 `45a3ed6eb43ad9b2 7707180b160f4151 035beb07d58bb88a`; cut 1
  `446acd7d0b5b5c02 02d4b86dbbf74b73 4088e34cfb2e59e1`; cut 2 `ad6c02ef27fc17c1 91d08dc0482afdc7
  25b30cf2fe703c11`; cut 3 `109e40fa7eae19a4 c9097b726b4eb328 579d91260c71d445` (737280-byte
  frames); default, L1, L2, L3 unchanged; validation_messages=0.
- Host ladder (worktree): `LADDER l4 … ms_med=6.497`, `l4c1 … ms_med=5.760`,
  `l4c2 … ms_med=4.682`, `l4c3 internal=480x384 … ms_med=3.075`, `LADDER done n=4`, rc 0.
- Plants, each in a copy: (a) l4c1 keeps FOG: t-look fails 2 checks; (b) a SHADE change on l4c3
  is refused by the parser (lit L4 needs PIXEL_LIGHT); a SHADOW or TRIS change fails t-look naming
  `shadow` or `tris`; (c) BENCH without `fog=`: the ladder fails, `LADDER done n=0`; (d) the
  ladder running l4c2 twice exits 0 and is caught only by reading the profile names. The live
  tree's status and diff were identical before and after.
- make aros and the six AROS targets PASS, 12 lines `und=0 r12=0`.
- Vulkan4AROS audit at `927da0ee`: 1 error, 0 warnings, in its own Phase 4b3n
  "texel-view-compatible storage dims" ("dispatch not recorded"); Kitty's patch cannot affect it.

## Commit

Committed on main as `97be537` ("M3m: the L4 cut ladder (D179-D182)"), 8 files. Which cut L4
ships with stays the owner's call after the Dell ladder run.
