# M3i run, review and commit: the L4 key light

> Source: Kitty session, Claude's review of the M3i Opencode run, 2026-12-17
> Collected: 2026-12-17
> Published: 2026-12-17

## Opencode's run

Harness2 (Step 5 preview) at `998f1b6` timed out (h2run exit 5, 160 messages) after writing
`build/m3i/census.txt` and a partly filled `build/m3i/report.md`; sections 4 (plants), 5 (files)
and 7 (reading and research) were left as placeholders. The census holds stale FAIL lines next to
later PASS lines:

- S-hash FAIL: the replay diff was only make's `Entering directory` lines and the folder the
  replays were written to, not a replay or hash change.
- S-order: later lines read `S-order means: top=120.1 left=102.33 right=86.41` and `S-order PASS`.
- S-lit: a later line reads `S-lit PASS size=1310720x3 shaders=6 pipelines=7 validation_messages=0`.
- S-canfail: cut off; plants b and c caught, plant a (the lit rule) `NOT CAUGHT`.
- S-ubsan PENDING in the census; its log ends `t-look checks=1015 fails=0`.

Changed: `shaders/FS_lit.frag` (new), `shaders/VS_iso.vert`, `src/app/main.cpp`,
`src/include/look.h`, `src/render/render_frame.cpp`, `src/render/render_init.cpp`,
`src/render/render_internal.h`, `tests/t-look.cpp`. `RenderLook` gained `u8 lit = 0;`; the
default member made `-Wclass-memaccess` flag three `RendCtx` memsets, now wrapped in a pragma.

## Review fix

The lit rule was written twice, in `main.cpp` and as `tlook_lit` in `t-look.cpp`, so a broken
engine rule passed t-look (plant a). It now lives once as `look_is_lit(const LookProfile&)` in
`src/look/look.cpp`, used by both. A planted `return false` gives
`FAIL D160: L4 lit flag is 1` and `t-look checks=1015 fails=1`.

## Re-run (fresh worktree, then main), lavapipe only

- `make test`, `make test-ubsan`, `kitty-lint src` rc 0; `t-look checks=1015 fails=0`.
- 72 HASH lines identical to main; `ROOMS PASS`; `make replays` leaves no change.
- Default and L1: `878c26097f01fc0c 43998564db836431 1934b465645ac710`; L2:
  `065f3cd24f9a2a2f 8608a5863ea0ab71 518750d00e29423f`; L3:
  `72fe0b5591da7515 9aa1315f47d42c19 ec06216575e53654`, all `shaders=5 pipelines=5`, unchanged.
- L4: `2470d546fd7b3b89 2188e11b2efa0712 44b87b13f4df6caa`, `shaders=6 pipelines=7`,
  `validation_messages=0`, two runs identical; Opencode's L4 frame 150 has the same prefix.
- Key-off: `7e18d8492071bbb7 b360c4408c03a62a f5028dcd36c76632`; against it, 0 pixels darker
  and 124280 of 327680 brighter in frame 000 (37.9%).
- `--plant-key-off` refused rc 2 in a release build and with L3.
- The L4 frame viewed: box tops brightest, then left faces, then right faces.
- `make aros` and AROS-M2, M3A, M4A, M3D, M3E, M3F PASS, 12 lines `und=0 r12=0`.
- Vulkan4AROS audit at `9005c5a5`: all checks passed.

Open: how the Vulkan4AROS shader interpreter handles `dFdx`/`dFdy`, which FS_lit uses, was
never reported (report section 7 left empty).

Committed on main as `50a522b` on 2026-12-17.
