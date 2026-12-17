# M3j run, review and commit: up to four L4 point lights

> Source: Kitty session, Claude's review of the M3j Opencode run, 2026-12-17
> Collected: 2026-12-17
> Published: 2026-12-17

## Opencode's run

Harness2 (Step 5 preview) at `fca4759` timed out (h2run exit 5, 140 messages). `build/m3j/census.txt`
holds only `S0.pin PASS`; `build/m3j/report.md` says "Status: IN PROGRESS" with sections 1–6 left
as "(to fill)". Section 7 (reading and research) is filled. The change and frames were harvested.

The left patch had `u32 want = LOOK_MAX_POINT_LIGHTS;` in `update_ubo`, so the profile's point count
was ignored and every L4 profile lit 4 lights. Opencode's own plant copy (`build/m3j/plant/a`) has
the correct `r.look.points` line, so a planted bug was left in the live tree. Opencode's own
`l4p0` frames (`2470d546fd7b3b89`) were rendered from a correct build.

## Vulkan4AROS answers (report section 7.5)

- `dFdx`/`dFdy`: the Vulkan4AROS VM has per-triangle analytic derivatives of input varyings since
  2026-09-12 and true 2×2 quad derivatives (Phase 2) since 2026-09-13, so FS_lit's derivatives of
  `vWorld` are supported.
- Loops with a uniform trip count and std140 UBO arrays with a dynamic index are recorded working
  (2026-06-16 control-flow article); no trip-count limit is recorded.

## Review fix

- `update_ubo`: `want = r.look.points < LOOK_MAX_POINT_LIGHTS ? r.look.points : LOOK_MAX_POINT_LIGHTS`.
- Plant check: with the old line, an L4 profile with 0 points rendered frame_000 `82a850a12b7a317e`
  (the 4-light frame); with the fix it renders `2470d546fd7b3b89`, M3i's L4 frame.
- Comments: "< 4 point lights" corrected to "≤ 4", and the garbled description of the four lights.

## Checks (review worktree, then main)

- `make test`, `make test-ubsan`, `kitty-lint src` rc 0; `t-look checks=1022 fails=0`.
- 72 HASH lines identical; `ROOMS PASS`; replays unchanged.
- Lavapipe frames (sha256 prefixes of frames 000/150/299):
  - default and L1 `878c26097f01fc0c 43998564db836431 1934b465645ac710`, L2 and L3 unchanged,
    `shaders=5 pipelines=5`, `points=0`.
  - L4 `82a850a12b7a317e 9e2e1ac909517f99 d74dafdf4eb317fa`, `points=4 shaders=6 pipelines=7`,
    `validation_messages=0`, identical on two runs.
  - L4 with 0 points `2470d546fd7b3b89 2188e11b2efa0712 44b87b13f4df6caa` = M3i's L4.
  - L4 with 1 point `273ca76167fa74aa c5e1eb83a2ae8172 f87f4c8e294241f7`, `points=1`.
- Add: against 0 points, 4 points make 0 pixels darker and 40162 brighter (12.3%) in frame_000.
- Cap: B+G+R sums of frame_000 rise 39778567 < 39907575 < 40094228 (0, 1, 4 points).
- Local: one light changes 16121 pixels of frame_000, all inside x163..391, y89..266, none darker.
- Strength: in frame_150 the largest channel gain is 62 and the median gain is 3; the lights are
  local, smooth pools but faint at the prompt's values (intensity 1.0, radius 4.0).
- `make aros` and AROS-M2/M3A/M4A/M3D/M3E/M3F PASS, 12 lines `und=0 r12=0`; Vulkan4AROS audit
  "All checks passed" at `b39f53f7`.
- Opencode's other plants were not re-run; its census never recorded them.

Committed on main as `8305535` on 2026-12-17.
