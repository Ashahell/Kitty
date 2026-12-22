# M3s assets/ skin v0: dispatch, run, review and commit

> Source: Harness2 run logs, census and the reviewer's own re-checks in the Kitty session, 2026-12-21 to 2026-12-22
> Collected: 2026-12-22
> Published: 2026-12-22

## Dispatch

Dispatched to Opencode through Harness2 on `nvidia/qwen/qwen4-35b-a3b`, pinned to `16dd388`, host
lavapipe only, no AROS guest boot. Decisions D210-D215: the `.kskin` mesh package ("KSKN",
version 1, 1-16 meshes, at most 1024 vertices and 3072 indices per mesh, 36-byte vertices, FNV-1a
64 trailer, mesh ids 1 and 2 required); the loader API (`as_load`, `as_skin_swap`,
`as_room_load`; a swap takes effect at the next room load); the built-in placeholder "Process 1"
(the old kitty geometry, 216 vertices and 324 indices per mesh); the `kitty-skin` packer;
`--skin FILE`, which logs `skin name=... meshes=...` or `skin_bad path=... reason=...`. Building
each kitty at the origin and translating it changes L2-L4 frames by 1-6 pixels; the new frame
prefixes were measured before dispatch and made the targets. Four can-fail plants.

## Run

One run, about 55 minutes, 143 messages, exit 0. Every census gate PASS. New files:
`src/assets/assets.cpp`, `src/assets/placeholder.cpp`, `src/include/assets.h`,
`tools/kitty-skin.cpp`, `tests/t-assets.cpp`, `data/skins/process1.kskin` and
`tests/skins/tall.kskin` (16896 bytes each). It is the first round on Qwen that needed no
re-dispatch.

## Reviewer's re-checks (scratch worktree at 16dd388 plus the patch)

- Frames on default, L1-L4 and the L4 cut match the targets; default and L1 unchanged.
- With `--skin data/skins/process1.kskin` the frames are byte-identical to no skin, logging
  `skin name=Process 1 meshes=2`. The tall skin logs `skin name=Tall test meshes=2` and differs.
- Missing file `reason=read`, empty file `reason=trunc`; the placeholder stays.
- `make test` 21 suites, `t-assets checks=65 fails=0`, HASH76 equal, `HASH skin.process1
  525b65901ad84fd4`, `HASH skin.tall 8e7eea9cc60f1a85`; replays 44 OK; ubsan and lint rc 0.
- `CENSUS rooms pass=63 fails=0 blocked=0`; `make aros` and six AROS gates PASS.
- Minor, left as is: `kitty_tris=648` is still a fixed number; after a failed load an earlier
  queued skin stays queued (the prompt asked for both "left empty" and "untouched").

## Commit

Applied on `main` as `337ac96` on 2026-12-22; build clean, `make test` 21/21. Pushed `321c82d..337ac96`.
