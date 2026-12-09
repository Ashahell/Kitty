# The M1 AROS cross-check became a repo gate

> Source: OpenCode session in `~/Work/Kitty/repo`, 2026-12-09
> Collected: 2026-12-09
> Published: 2026-12-09

# What landed

`tests/aros/m1-crosscheck.sh` plus `make m1-crosscheck`: the one-off cross-compile of M1's four
modules turned into a repeatable gate so no host commit can silently break the AROS portability
of the deterministic core again.

- Toolchain resolution, in order: `$AROS_CXX`, then
  `/home/miller/Work/Opencode/build/sdk/tools/crosstools/x86_64-aros-g++` (the only v1 gnu
  toolchain on this host). Sysroot: `$AROS_SYSROOT`, else the compiler's own `-print-sysroot`.
  Target flags: `$AROS_TARGET_CFLAGS`, else the gnu-family set
  (`-mcmodel=large -mno-red-zone -mno-ms-bitfields -fno-strict-aliasing -ffixed-r12`).
- It compiles the four M1 modules under the M0b warning set plus `-fwrapv`, links a 12-line AROS
  main with the plain driver, and gates: **compile** (0 warnings, empty warning logs),
  **link** (rc 0), **elf** (`Type: REL`, `OS/ABI: AROS`, `ABI Version: 1`, 0 UND GLOBAL) and
  **r12** (0 stale-r12 sites in our five objects; SDK dos-glue is exempt by the [S46] nuance).
- Env-only toolchain, nothing written outside its own output dir, and not part of
  `all`/`linux`/`tests`/`test` — the same convention as the other AROS targets.
- Result at commit time: `GATE compile PASS`, `GATE link PASS`, `GATE elf PASS`,
  `GATE r12 PASS`, `CROSSCHECK PASS`; the host gates (`make test`) unchanged and green.

# Still the lane's job

A full `make aros` needs the SDK to appear at `$(VK4A)/src/abi/v1/sdk/Developer/include` for the
`aros-precheck` realpath compare; the repo rule forbids writing into the Vulkan4Aros
`src/abi/v1/AROS*` tree, so the lane runner creates that symlink set. The guest-side proof
(H7 hash equality, H2 on AROS) needs a boot grant.