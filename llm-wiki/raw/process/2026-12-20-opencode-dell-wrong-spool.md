# Opencode reported "no active Dell session": it used the wrong spool

> Source: Kitty Claude Code session, 2026-12-20: Opencode's own session record
> (`~/.local/share/opencode/opencode.db`, session `ses_d72fb5490ffdYBDoJEafe3UhtM`),
> `~/Work/Opencode/build/dellvm/spike.log`, `/proc/1309/cwd`, `spike_server.py status`/`submit`.
> Collected: 2026-12-20
> Published: 2026-12-20

## Symptom

On 2026-12-20:

Opencode said it "cannot detect an active Dell AROS agent session" while the Dell showed
ATCPBIN connected. Its submits ended `[submit] TIMEOUT: no result after 30s`, and `status`
printed `pairs: (none configured — anonymous agents use the default spool)`.

## What was measured

- The server `spike-dell.service` (pid 1309) runs with working directory
  `/home/miller/Work/Opencode`, so its relative `--spool build/dellvm/spool` is
  `/home/miller/Work/Opencode/build/dellvm/spool`.
- Opencode ran from `/home/miller/Work/Kitty`:
  `cd /home/miller/Work/Kitty && python3 /home/miller/Work/projects/Vulkan4Aros/scripts/spike_server.py submit --spool build/dellvm/spool --wait 30 --exec "version"`.
  That queued into `/home/miller/Work/Kitty/build/dellvm/spool`, a folder no server reads
  (created at 12:14, still empty).
- It read an old copy of the server log, `build/m3o-run/logs/dell-spike-server.log`, which
  ends on 2026-12-19, instead of the live `/home/miller/Work/Opencode/build/dellvm/spike.log`.
- The live log showed the Dell connected: `[srv] session 7 (e6320): agent connected from ('192.168.1.60', 58157)`.
- From `/home/miller/Work/Opencode` the same check worked:
  `[exec] 'Version' -> rc=0 (56 ms)`, `Kickstart 51.51, Workbench 40.0`,
  `[submit] RESULT: PASS (agent e6320, session 7)`.

## Cause

A relative spool path resolved against the wrong working directory. The Dell and the
server were fine.

## The commands to use (full paths)

```bash
cd /home/miller/Work/Opencode
python3 -B build/vm/spike/spike_server.py status --pairs /home/miller/Work/Opencode/build/dellvm/spool/pairs.json
python3 -B build/vm/spike/spike_server.py submit --spool /home/miller/Work/Opencode/build/dellvm/spool --wait 60 --exec "Version"
tail -20 /home/miller/Work/Opencode/build/dellvm/spike.log
```

`status` must list `e6320 ... connected`; a `pairs: (none configured ...)` line means the
wrong spool or pairs file.
