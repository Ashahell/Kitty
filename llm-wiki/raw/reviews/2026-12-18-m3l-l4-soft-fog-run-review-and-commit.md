# M3l run, review and commit: L4 soft fog

> Source: Kitty session, Claude's review of the M3l Opencode run, 2026-12-18
> Collected: 2026-12-18
> Published: 2026-12-18

## Opencode's run

Harness2 (Step 5 preview) at `a16b291` finished (h2run exit 0, 156 messages) in time, with a full
report. Its census: `CENSUS chain ok gates=19 pass=19 fails=0 blocked=0`.

- Plants: (a) `look_fog` ignoring the FX bit fails t-look and S-nofog; (b) a black fog colour
  fails S-toward; (c) `d_near`/`d_far` swapped fails S-grad; (d) `fogc`/`fogd` swapped removes
  the fog and is caught by S-grad, not by S-toward. S-clean: the live tree was untouched.
- The report did not list the unfogged see-through Kitty, textured quad and UI as an open item,
  which the prompt asked for.

## Review

No change was needed: `build/m3l-final.patch` is Opencode's `changes.patch` byte for byte
(8 files: FS_lit.frag, m0_scene.cpp, main.cpp, look.h, look.cpp, render_frame.cpp,
render_internal.h, t-look.cpp).

Re-run on a fresh worktree at `a16b291`, lavapipe only:

- make test, test-ubsan and kitty-lint rc 0; `t-look checks=1034 fails=0`; 72 HASH lines
  identical to main; `ROOMS PASS`; replays unchanged.
- Frames (sha256 prefixes of 000/150/299):
  - default and L1 `878c26097f01fc0c 43998564db836431 1934b465645ac710`, L2 and L3 unchanged,
    `pipelines=5 fog=0`;
  - L4 `45a3ed6eb43ad9b2 7707180b160f4151 035beb07d58bb88a`, `shaders=6 pipelines=9 fog=1`,
    identical over two runs and in the debug build;
  - L4 without FOG `446acd7d0b5b5c02 02d4b86dbbf74b73 4088e34cfb2e59e1` (= M3k's L4), `fog=0`;
  - `validation_messages=0` on every run.
- Toward the fog colour (debug `--plant-alpha 1` pair): 102031/102016/102005 pixels changed,
  largest 84, 0 channel values outside the bound.
- Gradient: changed pixels 22710 in rows 0..169 against 3115 in rows 342..511.
- Kitty (opaque-Kitty pair): 982/997/1009 Kitty pixels, 0 moved by fog. In the release L4 frame
  the half-transparent Kitty's pixels do change, because the floor behind it is fogged.
- make aros and the six AROS targets PASS, 12 lines `und=0 r12=0`; Vulkan4AROS audit at
  `81f524bc`: "All checks passed".
- Image: the far side of the room is visibly hazier; the near walls are unchanged. The unfogged
  see-through Kitty stands out darker in the far haze.

## Commit

Applied to main and re-checked (host gates, HASH-SAME, ROOMS PASS, replays, the default, L3, L4 and
no-fog L4 frames as above, six AROS PASS). Committed as `256257a` on 2026-12-18.

Open: fog for the see-through Kitty, the textured quad and the UI.
