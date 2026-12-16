# M3f look profiles: Harness2 run, review and commit

> Source: build/m3f-run (h2dispatch output), build/m3f-run/harvest/build/m3f/census.txt and report.md, and the review in the Claude Code session
> Collected: 2026-12-16
> Published: 2026-12-16

The M3f run (Step 5 preview, pinned at `07a669e`) finished within Harness2's limit with its
report: `CENSUS chain ok gates=13 pass=13 fails=0 blocked=0`. The sandbox denied the Vulkan4AROS
directory again; the audit was run by its full path and read `Audit complete: 0 error(s),
0 warning(s)`. The run checked every D147 cell against the raw art bible and found none differing.
Built: `tools/look_parse.cpp` (396 lines) with 84 bad fixtures, `src/look/look.cpp` (113 lines),
`src/include/look.h` (165 lines), `data/look/l1.klook` to `l4.klook`, `tests/t-look.cpp`
(460 lines), `t-look checks=351 fails=0`, `HASH look.l1 e09e8659cd69a222`,
`HASH look.l2 21a53fc46024179c`, `HASH look.l3 a6d29d55b010d831`, `HASH look.l4 ae6ae965536d664e`.
The 5 plants each failed `t-look`.

Review fix: the tokenizer kept at most 8 words per line and silently dropped the rest; the parser
now refuses a line with more than 8 fields ("more than 8 fields on one line"), with a new fixture
`bad_fx_fields.klook`. After it: `t-look checks=353 fails=0`, the four look HASH lines unchanged.

Applied to `main` and committed as `2d408ca`. Gates on `main` before the commit: make test,
make test-ubsan and kitty-lint rc 0; make linux and make linux-debug rc 0, with 5 `look_`
symbols in `build/linux/kitty`; 68 HASH lines identical to `main` before the patch; make replays
left no change; `CENSUS rooms pass=45 fails=0 blocked=0`, `ROOMS PASS`; make aros rc 0 at
`und=0 r12=0`; `AROS-M2 PASS`, `AROS-M3A PASS`, `AROS-M4A PASS`, `AROS-M3D PASS`, `AROS-M3E PASS`,
`AROS-M3F PASS`.
