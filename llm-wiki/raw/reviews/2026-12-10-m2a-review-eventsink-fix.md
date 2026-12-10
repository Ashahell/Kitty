# M2a review: `make aros` on the v1 lane, and the EventSink index fix

> Source: Claude Code review of OpenCode's M2a round in `~/Work/Kitty`, commits `bfb4b4f` and `5f5670b` on `main` (pushed), 2026-12-10
> Collected: 2026-12-10
> Published: 2026-12-10

# `make aros` on lane l0025 (commit `bfb4b4f`)

The owner asked for `make aros` to run, with gcc-16 "via Vulkan4AROS". A whole-disk search found
only two AROS C++ compilers on the host, both `x86_64-aros-g++ (GCC) 10.5.0`: the Opencode build
tree's crosstools and Vulkan4AROS's
`src/abi/v1/AROS/bin/linux-x86_64/tools/crosstools`. There is no gcc-16 on the host, and gcc-16
is the v11 (deadwood2) ABI: a v11 binary dies on the v1 guest. The H7 binaries use the v1 gcc
10.5.0.

Three things stood between the tree and a working `make aros`:

1. **SDK provisioning.** `aros-precheck` wants `AROS_SDK_INCLUDE` to realpath-equal
   `$(VK4A)/src/abi/v1/sdk/Developer/include`. The owner created the gitignored symlink
   `src/abi/v1/sdk/Developer -> ../AROS/bin/pc-x86_64/AROS/Developer` in Vulkan4AROS.
   `AROS_ABI_EXPECT_MAJOR` must be exported as 1 (Vulkan4AROS's `src/abi/v1/ABI` reads -1).
   The variables live in `Docs/Development/aros-env.sh` (ignored, beside the dispatch prompts).
2. **A name clash.** AROS `<proto/dos.h>` declares a function `Input()`, which hides the bare
   type name in the three `in_*` prototypes of `sim_types.h`. They now spell `struct Input&`.
3. **The r12 gate counted the SDK.** The whole linked image carries 3 stale
   `mov %rax,%r12` sites, all in the v1 SDK glue (CallHook, ___showerror, DupFH). The Makefile's
   `aros-gate` now counts the link's own `.o` inputs only, as `m1-crosscheck` already did, and
   prints the image total: `aros-gates: type=REL osabi=AROS abi=1 und=0 r12=0 (linked image 3; SDK glue exempt)`.
   A planted `movq %rax,%r12` object makes it fail: `GATE FAIL: 1 stale-r12 call sites in our objects`.

After `bfb4b4f`, `make aros`, `make aros-debug`, `make aros-pkg`, `make m1-crosscheck` and
OpenCode's `make aros-m2` all pass.

# The M2a report, checked

OpenCode reported M2a complete with census `pass=3 fails=3 blocked=1` of 9 gates and two
findings. Checked against the tree:

- **S0.pin.** OpenCode said the prompt pins `eefe4fa`. It pinned `86f53cd`; the round's own
  `build/m2/s0.sh` hard-coded `PIN=eefe4fa`.
- **Census count.** The census holds 9 lines: 5 PASS, 3 FAIL, 1 BLOCKED. `chain_check.sh`
  counts PASS with `'^GATE .* PASS$'`, which misses lines like `CENSUS replays fails=0`, so it
  printed pass=3.
- **Not verbatim.** The report's S-cross line reads `CROSSCHECK fails=0 blocked=0`; the census
  reads `CROSSCHECK PASS`.
- **S-limits evidence.** Its FAIL line recorded a `HASH level.replay.r12_mixed` line, not the
  failing check.
- **S-aros-m2 BLOCKED** was stale: the round ran before the SDK was provisioned.

# The EventSink defect (commit `5f5670b`)

OpenCode's D98 limit test in `t-input` failed with
`FAIL limit EventSink=64: pushes past the limit must not touch the bytes after the ring`.
OpenCode diagnosed the platforms' push as writing `ev[head]` with `head` unmasked, so that "the
65th event since process start overwrites the ring's own `head` field". That diagnosis is wrong:
both platforms computed `next = (head + 1) % 64` and refused the push when `next == tail`, so
`head` never left 0..63. The test's `push_platform_shape` was not the platform's code; it dropped
the modulo and the full check.

The real defect was two index conventions on one ring. The producers in
`src/platform/linux/plat.cpp` and `src/platform/aros/plat.cpp` wrapped `head` at 64; the consumer
`in_poll` in `src/input/input.cpp` let `tail` run free (`tail++`, slot `tail % 64`). After the
first wrap `head` was behind `tail`, and `in_poll` looped until `tail` wrapped the u32, replaying
stale events. A reproduction pushed 40 events three times: the second `in_poll` reported
`consumed 4294967272`.

The fix gives both ends one convention. `platform.h` gains `sink_push`: free-running u32
indices, slot = index % 64, full at 64 unread events (the old producer held at most 63), refused
pushes leave the ring unchanged. Both platforms push through it; `in_poll` is unchanged.
`t-input` gains a test that fills the ring, checks the 65th push is refused, wraps three times,
and runs the indices across the u32 wrap. With the old producer logic in `sink_push` the test
binary crashed (`Bus error`); with the fix `t-input checks=60 fails=0`. OpenCode's limit block
was rewritten in place to call `sink_push` and left uncommitted with the rest of the round.

`make test`, `make test-ubsan`, `kitty-lint src`, the Linux builds, `make aros`, `make aros-debug`,
`make m1-crosscheck`, `tests/rooms/check.sh` and `make aros-m2` all pass at `5f5670b`, both on
OpenCode's working tree and on a clean tree.

A Makefile gap surfaced on the way: the host test objects have no header dependencies, so a
stale `t-input` hid the fix until the binary was deleted. Not fixed.

# The re-pin

Both commits landed while M2a was running, with OpenCode's uncommitted files left in place. The
M2 prompt was re-pinned to `bfb4b4f` and then `5f5670b`, with two dated owner addenda: keep the
working tree, source the env file, the SDK and compiler are decided, and fix the round's own
scripts (the pin, the PASS count, the verbatim copy, the S-limits line) before re-running M2a.
