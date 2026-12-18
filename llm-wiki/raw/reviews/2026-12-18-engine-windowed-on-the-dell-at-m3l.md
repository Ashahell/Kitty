# The engine windowed on the Dell E6320 at M3l: default, L3 and L4

> Source: the spike-server runs on the Dell (agent `e6320`, session 3017) in the Kitty session; logs in build/eng-dell/win/
> Collected: 2026-12-18
> Published: 2026-12-18

On 2026-12-18, on the owner's request ("can we run the enigine on the Dell again?"), the same
`build/aros/kitty` at `256257a`, still in `RAM:eng` from the headless runs, ran windowed on the
Dell's screen for 10 seconds per look:
`kitty --windowed --seconds 10 --spv RAM:eng/spv [--look …]` under `Stack 1048576`, its log
redirected to `Arostest:`.

| Run | Log line | Pipelines | frames | catchup_dropped | elapsed_us | rc |
|---|---|---|---|---|---|---|
| default | `look=0 internal=320x256 … fog=0` | `shaders=5 pipelines=5` | 432 | 68 | 9988066 | 0 |
| L3 | `look=3 internal=640x512 … fog=0` | `shaders=5 pipelines=5` | 438 | 62 | 9990879 | 0 |
| L4 | `look=4 internal=640x512 … lit=1 points=4 alpha=1 fog=1` | `shaders=6 pipelines=9` | 168 | 333 | 10209629 | 0 |

Every run: `surface=ok window_w=320 window_h=256`, `present_mode=IMMEDIATE swapchain_format=44
swapchain=320x256 images=2`, `validation_messages=0`. The window is 320x256 for every look, so
L3 and L4 render at 640x512 and are scaled into it.

Frames shown in 10 seconds: default 432, L3 438, L4 168 (about 17 a second, about 60 ms each). In
each run frames plus catch-up drops are about 500 ticks (432 + 68, 438 + 62, 168 + 333), the
50 Hz simulation over 10 s.
