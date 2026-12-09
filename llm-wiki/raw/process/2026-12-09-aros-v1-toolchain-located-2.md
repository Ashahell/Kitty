# The AROS v1 cross-toolchain is on this host (in the Opencode build tree)

> Source: OpenCode session in `~/Work/Kitty/repo`, 2026-12-09 (owner hint: "the Opencode
> project has the toolchain, possibly vulkan4aros")
> Collected: 2026-12-09
> Published: 2026-12-09

# What the earlier session record got wrong, and what is actually there

The M1 wrap-up record said the v1 toolchain was "exported but absent on this host". That was a
search-depth mistake (a `find -maxdepth 6` cannot reach
`Work/Opencode/build/sdk/tools/crosstools/x86_64-aros-g++`). The toolchain **is** here:

| Thing | Path |
|---|---|
| cross toolchain (gnu family, gcc 10.5.0) | `/home/miller/Work/Opencode/build/sdk/tools/crosstools` (`x86_64-aros-gcc`, `-g++`, `-collect-aros`, full binutils) |
| sysroot / SDK | `/home/miller/Work/projects/Vulkan4Aros/src/abi/v1/AROS/bin/pc-x86_64/AROS/Developer` (the v1 AROS tree's own build output; `-print-sysroot` resolves there by default) |
| ABI stamp | `/home/miller/Work/projects/Vulkan4Aros/src/abi/v1/ABI` reads `-1` (a stale stamp) |

`scripts/aros_build_env.sh` with `AROS_ABI=v1` still points `AROS_CXX` at the *provisioned*
layout `src/abi/v1/toolchain-core-x86_64/…`, which does not exist — so a consumer must point
`AROS_TOOLCHAIN`/`AROS_CXX`/`AROS_CC` at the Opencode crosstools (or set `AROS_BUILD_ROOT`)
explicitly. The v11 default path (`src/toolchain-core-x86_64`) has binutils but no gcc.

# What was verified with it (M1's four new modules, all clean)

Cross-compiled with the M0b flag set (`-mcmodel=large -mno-red-zone -mno-ms-bitfields
-fno-strict-aliasing -ffixed-r12`, `--sysroot=<sdk>`, `-std=c++20 -fno-exceptions -fno-rtti
-ffp-contract=off -Wall -Wextra -Werror -fno-pic -fno-pie -fno-stack-protector
-fno-strict-aliasing -mno-ms-bitfields -O2`, plus the M1 `-fwrapv`):

- `sim/sim.cpp`, `snapshot/snapshot.cpp`, `input/input.cpp`, `level/level.cpp` all compile
  with **0 warnings** under `-Werror`.
- Undefined symbols are only `memcpy` (sim, snapshot), `memset` (level) and the sim-family
  cross-references (`tick`, `hash_state`) — the same libc shape the M0b facts recorded.
- Linked the four objects plus a 12-line AROS main with the plain driver: link rc=0, and the
  binary passes the Makefile's ELF gate — `Type: REL`, `OS/ABI: AROS`, `ABI Version: 1`,
  **0 UND GLOBAL symbols**.
- The gate's stale-r12 counter reads **3** on that standalone binary, but the sites are
  `CallHook`, `DupFH.constprop.0` and `___showerror` inside the SDK's dos-glue objects —
  the [S46] libcall-glue nuance. **All five of our objects are r12=0.**

# What this changes for M2

The cross-compile of M1's deterministic core is verified **now**, not deferred to the lane.
What still needs the lane (or the owner): a full `make aros` needs the SDK to appear at
`$(VK4A)/src/abi/v1/sdk/Developer/include` (the Makefile's `aros-precheck` compares realpaths);
that path is the `sdk` provisioning stage's symlink set, and the repo rule forbids writing into
the Vulkan4Aros `src/abi/v1/AROS*` tree — so the lane runner (which owns that env) creates it.
The guest-side proof (H7 hash equality, H2 on AROS) remains a lane job with a boot grant.