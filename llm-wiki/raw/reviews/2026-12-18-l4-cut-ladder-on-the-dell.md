# The L4 cut ladder on the Dell E6320 at M3m

> Source: the spike-server run on the Dell (agent `e6320`) in the Kitty session; logs in build/ladder-dell/logs/
> Collected: 2026-12-18
> Published: 2026-12-18

On 2026-12-18, on the owner's request ("Run it"), `tests/perf/l4_ladder.aros` ran on the Dell from
`RAM:ladder`, with the AROS engine build of `main` at `3601fd3` (code of `97be537`, M3m;
`build/aros/kitty`, 230024 bytes), the six SPIR-V shaders and `l4`, `l4c1`, `l4c2`, `l4c3`
lookbins: 13 files, every put `sha_ok=True`, no reboot. `Execute RAM:ladder/go.aros` (a `CD
RAM:ladder` then `Execute l4_ladder.aros`) returned rc=0 in 46578 ms.

Library and device: `vk_loader="RAM:vulkan.library" v1.0`, `tier=lavapipe`,
`device="llvmpipe (LLVM 20.1.0, 256 bits)"`, BENCH `driver="Mesa 26.3.0 (LLVM 20.1.0)"`,
`lp_threads=0`.

| Profile | BENCH look fields | ms_med | ms_p95 | ms_min | rc |
|---|---|---|---|---|---|
| l4 | `internal=640x512 lit=1 points=4 alpha=1 fog=1` | 46.790 | 46.966 | 46.670 | 0 |
| l4c1 | `internal=640x512 lit=1 points=4 alpha=1 fog=0` | 41.684 | 41.824 | 41.552 | 0 |
| l4c2 | `internal=640x512 lit=1 points=1 alpha=1 fog=0` | 29.229 | 29.390 | 29.123 | 0 |
| l4c3 | `internal=480x384 lit=1 points=1 alpha=1 fog=0` | 18.740 | 18.858 | 18.670 | 0 |

Every run: 300 frames, `validation_messages=0`. The first frame of each run is slow (`ms_max`
1580.110 for l4, 1003.210 for l4c1, 988.373 for l4c2, 975.710 for l4c3); `init_ms` 340.468 for
the first run and 115.300 for l4c1.

Against the art bible §2.3 40 ms L4 baseline: L4 and cut 1 miss it; cut 2 (one point light, no
fog or bloom) meets it at 29.229 ms; cut 3 at 18.740 ms. Which cut L4 ships with is the owner's
decision.
