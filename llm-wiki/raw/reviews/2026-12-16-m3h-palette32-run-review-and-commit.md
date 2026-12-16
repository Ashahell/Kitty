# M3h palette32: Harness2 run, review and commit

> Source: build/m3h-run (h2dispatch output), build/m3h-run/harvest/build/m3h/census.txt and report.md, and the review in the Claude Code session
> Collected: 2026-12-16
> Published: 2026-12-16

The M3h run (Step 5 preview, pinned at `8f49cb2`) finished within Harness2's limit with its census
and report: `CENSUS chain ok gates=15 pass=15 fails=0 blocked=0`. The Vulkan4AROS audit was run by
its full path and read `Audit complete: 0 error(s), 0 warning(s)` at `80611327`. Its one departure:
the new palette parser was also added to the `test-ubsan` t-look link and to the `aros-m3f` t-look
link, without which both fail to link (`undefined reference to pal_parse_file`).

Plants: (a) `pal_decode` skipping the checksum, `t-look checks=1011 fails=8`; (b) the parser
accepting a duplicate index, `fails=1`; (c) `VS_iso.vert` keeping `& 15u`, the shifted frame
`41b792ed6c842ddf` against the default `878c26097f01fc0c`. (d) `rv_palette` filling entries 16–31
with a non-zero colour and (e) `--palette` writing alpha 0 were UNCAUGHT by the round's gates: no
gate reads the built-in palette's upper half, and no shader reads the palette's alpha.

Review (fresh worktree at `8f49cb2`, rendering only with
`VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.json`):

- `make test`, `make test-ubsan` and `kitty-lint src` rc 0; `make shaders linux linux-debug` rc 0.
- 72 HASH lines byte-identical to `main`; `CENSUS rooms pass=45 fails=0 blocked=0`, `ROOMS PASS`;
  `make replays` left the corpus unchanged.
- `data/pal/m0.kpal` holds exactly the 16 colours of `rv_palette` (compared entry by entry).
- Frames with no option, with `--palette build/pal/m0.palbin`, and with L1 plus `m0` all read
  `878c26097f01fc0c 43998564db836431 1934b465645ac710`, `validation_messages=0`.
- `m0_hi` with `--plant-pal-shift 16` equals the debug default; `m0_hi` unshifted reads
  `41b792ed6c842ddf 2b70ca6ff63778ad eb645217b1c3074c`.
- An added check for plant (d): the built-in palette with `--plant-pal-shift 16` and
  `--palette build/pal/m0.palbin --plant-pal-shift 16` both read `8cdf93776ff905c0` in all three
  frames, so the built-in upper 16 entries equal the loaded record's zeros. The check is not in any
  committed test: t-look cannot reach `rv_palette`, which lives in the Vulkan renderer.
- `--look l4.lookbin --palette m0.palbin` rc 2, a junk 132-byte record rc 2, release
  `--plant-pal-shift 16` rc 2, debug `--plant-pal-shift 23` rc 2.
- `make aros` and AROS-M2/M3A/M4A/M3D/M3E/M3F PASS, 12 aros-gates lines `und=0 r12=0`; the audit
  read 0 errors, 0 warnings.

Review fix: `linux-debug` did not depend on the compiled palette (`linux` did); it now builds
`$(PAL_BINS)` too. Final patch: 36 files, +867/−28.

Applied to `main` and re-checked there (the same host gates, the 72 HASH lines, ROOMS PASS, the
replays, the default/`m0` frames and the shift-16 check, the AROS targets), then committed as
`f104a13`.
