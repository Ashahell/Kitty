# AROS 79f9976d5b kernel: undefined `__cli` stopped every lane boot; local fix; lane CD boots

> Source: host diagnosis and owner test boots in the Kitty M2b session, 2026-12-10
> Collected: 2026-12-10
> Published: 2026-12-10

# What M2b's second run hit

OpenCode's second M2b run spent all 3 granted boots (`build/m2/boots.txt` lines at
2026-12-10T11:08:34, 11:31:46 and 11:46:55). Each guest halted with `EIP=0030ca11 HLT=1`, serial
0 bytes and a black screen. H7 and H2-AROS stayed BLOCKED; the 9 host gates PASS. Its report is
kept as `build/m2/report.run2.md`.

# Diagnosis (owner boots outside the lane, not counted against the grant)

- The stock upstream ISO (`distfiles/aros-pc-x86_64.iso`) halts the same way, so the lane CD's
  overlay is not the cause. `0x30ca11` is in `bootstrap_halt`.
- A copy of the CD with `debug=serial` on the GRUB line printed:

      [ELF Loader] Undefined symbol '__cli'
      Kickstart ELF: Relocation error in section 2!
      Failed to load the kickstart
      *** SYSTEM PANIC!!! ***

- `__cli` is a macro, `#define __cli()     __asm__ __volatile__("cli": : :"memory")`, in
  `arch/all-pc/kernel/kernel_debug.h:32`. `arch/x86_64-pc/kernel/kernel_debug.c:25` calls it,
  and the build warns `implicit declaration of function '__cli'`. `nm` shows `U __cli` in
  `gen/rom/kernel/kernel/arch/kernel_debug.o` and `gen/kobjs/kernel_resource.o`.
- The dependency file lists `arch/all-pc/kernel/kernel_debug.h` for that object, so why the
  macro is not visible is not established.
- The old v1 tree (`10ff84d828`) build has the same `U __cli` in both objects.
- The SMP variant (`--enable-target-variant=smp`) has the same `U __cli`. Building it also
  showed that `config/features.status` from the non-SMP build stops the SMP build from writing
  its own `compiler.cfg` (`posixc_startup.c: No such file or directory`); moving the file aside
  fixed that. The non-SMP `features.status` was put back afterwards.

# Local fix (uncommitted, in `~/Work/aros-up/AROS`)

`arch/x86_64-pc/kernel/kernel_debug.c`, after `#include "kernel_debug.h"`:

    #ifndef __cli
    #define __cli()     __asm__ __volatile__("cli": : :"memory")
    #endif

After a rebuild `kernel_resource.o` has no `U __cli` and the build has 0 `implicit declaration
of function '__cli'` warnings. Not sent upstream.

# Second fault: AROSTCP modules

With the kernel fixed the guest reached the desktop, but AROSTCP printed `module library
netconfig.atcp: not found, or it could not be opened.` AROSTCP 5.5x opens its modules from the
`Libs` directory next to its `C` directory (`bsdsocket/kern/net_modload.c`, `netmodlib_open`);
the lane's `NETUP` copied only `C` into `RAM:net/c`. `NETUP` now also copies
`SYS:System/Network/AROSTCP/Libs` to `RAM:net/Libs`.

# Result

- Lane CD rebuilt: `lane_iso sha256=cfa57788bcf4dc2eebc56b60790d702fb86a90c0dcc6cfce26d12a7098aedd31 bytes=705607680`
  (`ISO-MANIFEST.txt`).
- Owner test boot (outside the lane): `net0 is now online`, `net0: probed, no conflict:
  10.0.2.15`, and the host server logged `agent connected from ('127.0.0.1', 42870)`, then
  `agent disconnected while idle` and a second connection (not investigated).
- The owner granted 3 more boots: `BOOTS GRANTED: 6` (3 spent plus 3 new), sixth addendum in the
  M2 prompt. The runner must count only non-empty lane boot records (the dry-boot stub left
  0-byte `boot-<epoch>.txt` files in `~/Work/lanes/l0025/`). OpenCode was re-dispatched as a plain
  `opencode run`: Harness2's sandbox hides the systemd user bus, so it cannot boot the lane.
