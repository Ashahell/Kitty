# M3k run, review and commit: L4 alpha-blend transparency

> Source: Kitty session, Claude's review of the M3k Opencode run, 2026-12-17
> Collected: 2026-12-17
> Published: 2026-12-17

## Opencode's run

Harness2 (Step 5 preview) at `4ea7721` finished (h2run exit 0, 113 messages) with a full report.
Its census: `CENSUS chain ok gates=20 pass=18 fails=2 blocked=0`.

- S-one FAIL: "one_a vs one_b differ in 359 px" (alpha 1 against the old path).
- S-half FAIL: the average held at 549/982 single-surfaced Kitty pixels, but 433 px at the cat's
  overlapping-box seams exceeded it (max 56.5).
- S-canfail: plants (c), (d), (e) caught; (a) and (b) reported uncaught.
- S-clean PASS: no plant edit was left in the live tree.
- Departures: none.

Cause: the prompt's D171 turned depth writes off for PIPE_ALPHA. The see-through Kitty is built from
9 overlapping boxes, so faces hidden behind its front surface blended too. The design was at fault,
not Opencode's code, which follows the prompt.

## Review fix

A depth pre-pass pipeline, `PIPE_ALPHA_Z` (`pip[8]`): FS_dither with colour writes off and depth
writes on. `r_draw` draws the see-through draws first through it, then blended through PIPE_ALPHA,
whose `LESS_OR_EQUAL` test passes only each pixel's nearest see-through surface. Same shader, so
still 6 shaders; L4 logs `shaders=6 pipelines=9`. Limit: where two separate see-through objects
overlap, only the front one shows; the M0 scene has one.

## Checks (review worktree, then main)

- make test, test-ubsan, kitty-lint rc 0; `t-look checks=1028 fails=0`.
- 72 HASH lines identical to main; `ROOMS PASS`; replays unchanged.
- Lavapipe, all `validation_messages=0`:
  - default `878c26097f01fc0c 43998564db836431 1934b465645ac710`, L3
    `72fe0b5591da7515 9aa1315f47d42c19 ec06216575e53654`, both `shaders=5 pipelines=5`;
  - L4 `446acd7d0b5b5c02 02d4b86dbbf74b73 4088e34cfb2e59e1`, two runs and the debug build identical;
  - `--plant-alpha-off` gives M3j's L4 `82a850a12b7a317e 9e2e1ac909517f99 d74dafdf4eb317fa`;
  - S-one and S-zero: alpha 1 and alpha 0 equal the old path byte for byte;
  - S-half: largest |m-(o+z)/2| = 0.5, frame_000 o!=z pixels = 982;
  - S-local: 2988 changed pixels over 3 frames, 0 outside the Kitty.
- Refusals: release `--plant-alpha-off` and `--plant-alpha 0.5`, debug L3 `--plant-alpha-off`,
  debug L4 `--plant-alpha 2` all rc 2.
- AROS: six PASS lines, 12 lines `und=0 r12=0`. Vulkan4AROS audit "All checks passed" at `81f524bc`.
- The L4 frame shows the sixth Kitty see-through over the floor.
- Opencode's plants were not re-run.

Committed on main as `6489557`.
