# M3g look render size: Harness2 run, review and commit

> Source: build/m3g-run (h2dispatch output), build/m3g-run/harvest/build/m3g/census.txt and report.md, and the review in the Claude Code session
> Collected: 2026-12-16
> Published: 2026-12-16

The M3g run (Step 5 preview, pinned at `b2a1ced`) hit Harness2's time limit after its census and
report were written: `CENSUS chain ok gates=15 pass=15 fails=0 blocked=0`. The sandbox denied the
Vulkan4AROS directory again; the audit was run by its full path and read `Audit complete: 0 error(s),
0 warning(s)`. The 5 plants were each caught. Its departures: `--look` is refused with
`--tier-probe`; `RenderLook` and `look_blit_rect` are declared in `look.h` so `look.cpp` stays
Vulkan-free; the target reaches the renderer through `r_set_look()` because `render_types.h` was
outside the WRITE list; L4's linear rectangle is the largest centred rectangle of the displayed
aspect that fits (1350x1080 at (285,0) in a 1920x1080 window). The report flagged a risk it left
alone: `RendCtx::pixels` is now 640x512x4 (1,310,720 bytes), and `probe_render_device` kept a whole
`RendCtx tmp;` on the stack, past the 256 KiB AROS startup-stack floor.

Review fix: the probe's context moved to file scope (`static RendCtx g_probe_ctx = {};`). The
tier probe still passes on lavapipe with the debug build: `candidate=lavapipe coverage_px=1192
mismatched_px=0 ok=1`. A misleading comment above `look_range_ok` was corrected.

Review re-run (lavapipe only, `VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.json`): default
and L1 frames byte-identical, default sha256 prefixes `878c26097f01fc0c`, `43998564db836431`,
`1934b465645ac710`; L2 internal 640x256 (655360-byte frames), L3 and L4 640x512 (1310720-byte
frames); `validation_messages=0`; two runs identical for every level; a junk profile is refused
with `look_refused` and rc 2. `t-look checks=777 fails=0`.

Applied to `main` and committed as `ff474e6`. Gates on `main` before the commit: make test,
make test-ubsan and kitty-lint rc 0; make linux and make linux-debug rc 0; 72 HASH lines identical
to `main` before the patch; make replays left no change; `CENSUS rooms pass=45 fails=0 blocked=0`,
`ROOMS PASS`; default frames match the three prefixes above and the L4 frame matches the review
run; make aros rc 0 at `und=0 r12=0`; `AROS-M2 PASS`, `AROS-M3A PASS`, `AROS-M4A PASS`,
`AROS-M3D PASS`, `AROS-M3E PASS`, `AROS-M3F PASS`.
