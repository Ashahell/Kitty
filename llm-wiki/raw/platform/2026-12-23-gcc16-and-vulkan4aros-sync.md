# Kitty back in step with Vulkan4AROS: gcc 16.2.0, launcher, driver news

> Source: Kitty session, 2026-12-23; Vulkan4AROS checkout at 4771e7cd: decisions/2026-12-22-abiv11-no-longer-a-target.md, llm-wiki/log.md, llm-wiki/raw/articles/2026-12-22-driver-concurrent-apps.md, 2026-12-22-gcc-driver-byte-memmove.md, 2026-12-23-p4-our-vulkan-library-retired.md
> Collected: 2026-12-23
> Published: 2026-12-23

The owner asked "are we still in sync with the vulkan4aros project?" and then said "Switch after M3x".

## Compiler

- Vulkan4AROS rebuilt its v1 lane on upstream master with GCC 16.2.0 on 2026-12-10. Kitty stayed on
  gcc 10.5.0 of `~/Work/aros-up/AROS` (`79f9976d5b`).
- `Docs/Development/aros-env.sh` (gitignored, so this is its record) now takes the compiler from
  `~/Work/projects/Vulkan4Aros/src/abi/v1/toolchain-core-x86_64` and the SDK from
  `src/abi/v1/sdk/Developer/include` there. `AROS_TREE` is unset by default; setting it before sourcing
  the file selects a tree's own crosstools and SDK, e.g. `AROS_TREE=$HOME/Work/aros-up/AROS` for 10.5.0.
- The file's old comment, "Not gcc-16: that is the v11 (deadwood2) ABI", was wrong: gcc 16.2.0 with the
  ABIv1 SDK gives `type=REL osabi=AROS abi=1`.
- Checked at `ef54c31`: `tools/gates.sh` 9/9 PASS with gcc 16.2.0; every `aros-gates` line `und=0 r12=0`;
  aros_lint 0 ERR, 0 WARN; stack 63664 of 262144 bytes. With `AROS_TREE` set to the old tree the aros and
  stack gates also pass (stack 63608). **The gcc 16.2.0 build has not run on AROS.**

## Target

ABIv11 is no longer a target for any AROS project (owner decision, 2026-12-22): Deadwood announced that it
stops as a full system release; its programs run on ABIv1 through the "Eleven" add-on, which is not meant
for drivers. The Dell E6320 has run ABIv1 since early December 2026.

## Vulkan driver (`v4a.hidd`, behind upstream's `vulkan.library`)

- **Two programs at once** crashed it (`0x80000003`, one global VM and recording state, no lock). Since
  `a016fb4b` one recursive lock guards the driver, and since `2986fd13` a second program's
  `vkCreateInstance` no longer clears the first's objects. Dell: full lane 17/17 PASS.
- **Memory copies** went one byte per step in the GCC build. Since `fb2b4af2` they move 32 bytes per step:
  juggler_rt in QEMU 279 s before, 22.2 s after. The fixed GCC build was not run on the Dell; the clang
  build there did not change in speed.
- **Their own app-facing `vulkan.library` is retired** (`4771e7cd`, 2026-12-23): applications open upstream's,
  and `v4a.hidd` is only the driver behind it. Kitty has used upstream's since M3c, so nothing changes here.

## Launcher

`tools/h2/h2_dispatch_launch.sh` takes over two things from Vulkan4AROS's: `DIR/stop_report.txt` (why a run
ended), and `--max-chars` (default 4000000), because h2run's own default cut the M3x and M3y trajectories at
about 100000 characters. Tested with a stand-in for h2dispatch, not yet with a real run.

## Still open

- The last Kitty engine run recorded on the Dell is of 2026-12-18, before the driver changes; rooms have
  never run on AROS. The next Dell run needs the owner's go-ahead.
