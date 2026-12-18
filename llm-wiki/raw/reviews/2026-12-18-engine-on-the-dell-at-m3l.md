# The engine on the Dell E6320 at M3l: default, L3 and L4 headless

> Source: the spike-server runs on the Dell (agent `e6320`, session 3017) in the Kitty session; logs and frames in build/eng-dell/
> Collected: 2026-12-18
> Published: 2026-12-18

On 2026-12-18, on the owner's request ("we should test the engine on the Dell"), the AROS engine
build of `main` at `256257a` (M3l, `build/aros/kitty`, 229864 bytes) ran on the Dell from
`RAM:eng`, with the six SPIR-V shaders and the L3 and L4 profiles: 12 files, every put
`sha_ok=True`, no reboot. Each run was
`kitty --headless --frames 300 --dump 0,150,299 --out RAM:eng/<n> --spv RAM:eng/spv [--look …]`
under `Stack 1048576`, its log redirected to `Arostest:`. This is the first Dell run of the
engine since the M3c port (2026-12-13, 3 frames), and the first of the look profiles, the
32-entry palette, `FS_lit`, the point lights, the alpha blend and the fog on AROS.

Library and device (every run): `vk_loader="RAM:vulkan.library" v1.0 id="vulkan.library 1.0
(10.12.2026)"`, `tier=lavapipe`, `device="llvmpipe (LLVM 20.1.0, 256 bits)"`.

| Run | Log line | Pipelines | elapsed_us (300 frames) | rc |
|---|---|---|---|---|
| default | `look=0 internal=320x256 … lit=0 points=0 alpha=0 fog=0`, `palette=builtin n=16` | `shaders=5 pipelines=5` | 2183328 | 0 |
| L3 | `look=3 internal=640x512 … lit=0 points=0 alpha=0 fog=0` | `shaders=5 pipelines=5` | 3273338 | 0 |
| L4 | `look=4 internal=640x512 … lit=1 points=4 alpha=1 fog=1` | `shaders=6 pipelines=9` | 15739226 | 0 |

Every run: `ticks=300 catchup_dropped=0 frames=300`, `validation_messages=0`.

Per frame (elapsed_us / 300, three frame dumps included): default about 7.3 ms, L3 about 10.9 ms,
L4 about 52.5 ms. L4 is over the art bible's 40 ms baseline frame on lavapipe on this machine.
This is a headless run, not a `--bench` measurement.

Frames against host lavapipe (`llvmpipe (LLVM 23.1.5, 256 bits)`, same commit): no frame is
byte-identical. The differences are small clusters at the same places in every frame:

- default: 71 of 81920 pixels per frame (0.09%), largest 122;
- L3: 213 to 217 of 327680 pixels (0.07%), largest 122;
- L4: 216 to 221 of 327680 pixels (0.07%), largest 88.

Each differing pixel shows one surface's colour on one side and another surface's colour on the
other, in small runs along a few rows: where two surfaces meet, the two llvmpipe versions pick a
different winner. The L4 frame viewed as an image matches the host's: lit, fogged at the far
side, the see-through Kitty in place.
