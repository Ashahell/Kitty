# Lane l0025 is gone; AROS updated to upstream for a diskless M2b lane

> Source: host checks and owner decisions in the Kitty M2b session, 2026-12-10
> Collected: 2026-12-10
> Published: 2026-12-10

# M2b's first dispatch booted nothing

OpenCode's M2b run (PHASE M2b, BOOTS GRANTED 3, pin `dadf22d`) closed the three pre-boot items,
re-ran the M2a gates (9 PASS) and stopped at the boot: `tests/aros/lane_run.sh` exited rc=4 with
`no launcher: /home/miller/Work/projects/Vulkan4Aros/scripts/lane_l0025_boot.sh`. Census
`gates=11 pass=9 fails=0 blocked=2` (H7 and H2-AROS BLOCKED). No `boots.txt` line was written;
the 3 boots are unspent.

# What the host check found

- The launcher exists only on Vulkan4AROS `origin/master` (last change `cf04e964`); the
  checkout is on branch `t8-workgroup-size`, which does not have it.
- The lane's disks are gone: the launcher boots `~/Work/vms/aros_l0025_dh0.img` and
  `~/Work/vms/aros_l0025_dh1.img`, and `~/Work/vms` does not exist. No copy was found on any
  mounted drive (the encrypted home, `/mnt/windows-nvme`, `/mnt/data`, `/mnt/windows-sdb2`), in
  snapper (it covers `/` only), or on GitHub (Vulkan4Aros history holds only
  `vms/disks/vulkan_test_new.qcow2`; no release of any AROS-related repo carries a disk image).
- Lineage on record: `aros_l0025_dh0.img` was a reflink of `aros_rebase_dh0.img`, itself
  `cp --reflink=always aros_v1j_dh0.img aros_rebase_dh0.img`.
- `src/abi/v1/AROS` on this host is a blobless clone detached at upstream `10ff84d828`
  (2026-11-16) with one tracked change (`workbench/libs/mesa/libvulkan_runtime/mmakefile.src`) and
  untracked hand-placed `strings.h` files where catalog submodules were not checked out.

# Owner decisions, 2026-12-10

- Rebuild the lane only if absolutely required. Kitty's M2 guest run needs RAM: and the agent
  only (`run_m2.aros` runs from `RAM:kitty`), so no lane disks: a diskless boot of a Live CD that
  starts the agent itself.
- Build that CD from current upstream, not the old tree: upstream was 381 commits ahead of
  `10ff84d828` at `79f9976d5b` (2026-12-10), including
  `2204990a5e posixc: fix two exit-time faults in __posixc_nixmain`,
  `0fe97d9b7c dos: close a process's current streams at exit (#2589)`,
  `1755175d5d dos: Refuse hunk relocations that fall outside the file's hunks (#2562)`,
  `1fad934be0 stdc: accept small power-of-two alignments in aligned_alloc() (#2473)`,
  `79f9976d5b exec: release task storage after the task has stopped (#2514)` and six AROSTCP
  changes.

# The update

- Worktree `~/Work/aros-up/AROS` detached at `79f9976d5b`; the deployed `src/abi/v1/AROS` is
  untouched. Configured as the old tree was (`--target=pc-x86_64`); configure picks binutils
  2.32 and gcc 10.5.0 crosstools, the same compiler as before.
- First build stopped in `rom/security`: `'MSG_BADENTRY_PASSWD' undeclared`. Its catalogs are a
  git submodule (`rom/security/catalogs`, aros-translation-team), not checked out. After
  `git submodule update --init --recursive` (78 submodules) the build was resumed.
- Diskless lane files in `~/Work/lanes/l0025/diskless/`: `boot.sh` (master's launcher, both
  disks replaced by one IDE CD `-boot d`; unit `l0025-qemu`, monitor 4479, ports 9099/9100 and
  the KVM rule unchanged; the boot record adds the ISO and its sha256), `make_iso.sh` (xorriso
  remaster: overlay added, boot image replayed) and `overlay/` (`NETUP`, `AROSTCP_IF` for
  rtl8139, `AROSTCP_ROUTES`, `ATCPBIN` sha256 `ce7f188bd5cd48793e259d12487295ae8e82334d852a3dd6ad6ab2b0f843b3eb`,
  and `S/User-Startup` starting `CD0:ATCPBIN agent 10.0.2.2 9099`).

# Still to do

Finish the build and `make distfiles`; remaster the ISO; point `aros-env.sh` at the new tree and
rebuild Kitty's AROS binaries; re-dispatch M2b with `lane_run.sh` aimed at the diskless launcher,
without the M0b audio and DH1 steps, and with its ledger in `build/m2/boots.txt` (it writes
`build/m0b23/boots.txt` today).
