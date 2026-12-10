# AROS 79f9976d5b built; the diskless lane CD; Kitty builds on it

> Source: build logs and checks in the Kitty M2b session, 2026-12-10; Kitty commit `8dd6a85`
> Collected: 2026-12-10
> Published: 2026-12-10

# The AROS build

- Tree `~/Work/aros-up/AROS`, upstream `79f9976d5b1ae5303d9dc292329456253b0acae1`, configured
  `--target=pc-x86_64` (binutils 2.32, gcc 10.5.0 crosstools built in the tree).
- After the 78 submodules were checked out, `make -j8` and `make -j8 distfiles` both finished
  (`BUILD-OK`, `DISTFILES-OK`). The Live ISO is `AROS/distfiles/aros-pc-x86_64.iso`, 705445888
  bytes, volume `AROS Live CD`, 344456 blocks.

# The lane CD

- Remastering that ISO with `xorriso -indev … -outdev … -map … -boot_image any replay` failed:
  `libburn : FAILURE : Premature end of input encountered. Missing: 695205888 bytes`.
- `~/Work/lanes/l0025/diskless/make_iso.sh` builds the CD instead from the system tree
  (`bin/pc-x86_64/AROS`) plus `overlay/`, with the tree's own `grub-mkrescue` and the options of
  `arch/x86_64-pc/boot/iso/mmakefile.src`: `Writing to 'stdio:…/l0025-diskless.iso' completed
  successfully.`
- `ISO-MANIFEST.txt`: `aros_tree=/home/miller/Work/aros-up/AROS head=79f9976d5b1ae5303d9dc292329456253b0acae1`,
  `lane_iso sha256=221c0fc2e7d4383543fffa54ea49575c07382d6aba0330a19adf0885f327c8b8 bytes=705607680`;
  overlay `ATCPBIN` `ce7f188bd5cd48793e259d12487295ae8e82334d852a3dd6ad6ab2b0f843b3eb`,
  `S/User-Startup` `376df77c5bdc2649a15d662783c8741ca46ced6be83b5907b0ed648cfd08c8e9`.
- `LANE_DRYRUN=1 boot.sh`: `-drive file=…/l0025-diskless.iso,format=raw,if=ide,index=0,media=cdrom,readonly=on`,
  `-m 2048 -smp 4 -enable-kvm -cpu host`, rtl8139 user networking, monitor
  `tcp:127.0.0.1:4479`, `-boot d`; `no unit created, no disk touched`.

# Kitty on the new tree

- `Docs/Development/aros-env.sh` selects the tree with `AROS_TREE` (default `~/Work/aros-up/AROS`);
  the SDK is `$AROS_TREE/bin/pc-x86_64/AROS/Developer/include`.
- The first `make aros-m2` stopped: `stale SDK: /home/miller/Work/aros-up/AROS/bin/pc-x86_64/AROS/Developer/include`.
  `aros-precheck` accepted only `$(VK4A)/src/abi/v1/sdk/Developer/include`.
- Commit `8dd6a85` "aros-precheck: follow AROS_TREE for the SDK and compiler": with `AROS_TREE`
  set, the SDK must be that tree's and `AROS_CXX` must come from it; without it, the old path.
- Results: `make aros-m2` five times `aros-gates: type=REL osabi=AROS abi=1 und=0 r12=0 (linked image 3; SDK glue exempt)`
  and `AROS-M2 PASS`; `make aros` from clean the same gate line, rc=0; the old tree still passes
  the precheck (`rc=0`); a compiler from the other tree is refused.
- Not fixed: the `make aros` rule for `src/platform/aros/plat.cpp` still passes
  `-idirafter /home/miller/Work/projects/Vulkan4Aros/src/abi/v1/core-pc-x86_64/bin/pc-x86_64/AROS/Developer/include`,
  a directory that no longer exists.

# M2b re-dispatched

The M2 prompt pins `8dd6a85` with a fifth owner addendum (diskless launcher, ledger in
`build/m2/boots.txt`, no AHI or DH1 steps, a diskless prelude copy under `build/m2/`); OpenCode
was started on it with BOOTS GRANTED 3, none used.
