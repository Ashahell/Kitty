# M3n runs, review and commit: graphics settings

> Source: Kitty session, the M3n Opencode runs and Claude's review, 2026-12-18
> Collected: 2026-12-18
> Published: 2026-12-18

## The runs

On 2026-12-18 M3n took five launches:

- Step 5 preview, twice at about 15:13 and 15:17: each stopped after 4 messages on "Inference
  connection error while making inference request", nothing written.
- Owner: "try the Qwen 35B-A3B from the Nvidia provider in Opencode". `nvidia/qwen/qwen4-35b-a3b`
  stopped after 2 messages: "Model unavailable: nvidia/qwen/qwen4-35b-a3b". That launch also used
  the default ref (HEAD `5bec8c9`), not the prompt's pin; later launches passed `--ref 985944f`.
- Owner: "try nemotron 3.5 lightning 30B A3B". `nvidia/nvidia/nemotron-3.5-lightning-30b-a3b`
  ran 403 messages and stopped without passing: its report said "20/69 check failures
  (settings_parse issue under investigation)". Its lower-casing loop never terminated the copied
  string, `main.cpp` never called `look_apply_settings`, and it left `*.bak` copies and a
  `settings_debug.cpp`. It ran no gate.
- Owner: "Re-dispatch". The prompt gained a section listing those defects; Step 5 preview at
  `985944f` started about 16:18 and finished about 18:10 (130 messages):
  `CENSUS chain ok gates=16 pass=16 fails=0 blocked=0`. Plants (a)-(c) failed t-settings; (d)
  (settings_load never reading the variables) was caught by S-set. One departure: `settings.h`
  includes `platform.h` for `u8`, as `look.h` does; t-settings still links no platform object.

## Review (fresh worktree, lavapipe only)

The only change was a final newline on four new files. make test (`t-settings checks=146
fails=0`, `t-look checks=1058 fails=0`), test-ubsan and kitty-lint rc 0; 72 HASH lines
identical; ROOMS PASS; replays unchanged. Frames: no variable gives default, L1-L4 unchanged;
with l4, `KITTY_FOG=OFF` gives cut 1 `446acd7d0b5b5c02 02d4b86dbbf74b73 4088e34cfb2e59e1`, plus
`KITTY_POINTLIGHTS=1` cut 2 `ad6c02ef27fc17c1 91d08dc0482afdc7 25b30cf2fe703c11`, plus
`KITTY_RESOLUTION=REDUCED` cut 3 `109e40fa7eae19a4 c9097b726b4eb328 579d91260c71d445`;
`" off"` gives cut 1; the lowest settings leave L1, L2, L3 and the unprofiled run unchanged;
`KITTY_POINTLIGHTS=9` logs `settings_bad key=Kitty/PointLights value=9` and renders L4;
validation_messages=0 everywhere. make aros and the six AROS targets PASS, 12 lines
`und=0 r12=0`, settings.o and settings_env.o in the AROS engine. Vulkan4AROS audit at
`95f0403e`: the same 1 error as before the round.

## Commit

Committed on main as `35f2f8b` ("M3n: graphics settings (D183-D186)"), 9 files, after the same
gates passed on main. The settings menu, the font and `settings_set` are M3o.
