# The Dell's ATCPBIN "doesn't start": the spike-dell service was stopped

> Source: owner session (Claude Code, Vulkan4Aros working directory), 2026-12-19:
> `systemctl --user status spike-dell.service`, `~/.config/systemd/user/spike-dell.service`,
> `ufw status verbose`, `nft list ruleset`, `ping`, `ip -4 -br addr`,
> `~/Work/Opencode/build/dellvm/spike.log`, `journalctl --user`.
> Collected: 2026-12-19
> Published: 2026-12-19

## Symptom

After the owner rebooted the Dell E6320, its agent (`e6320`) never showed up: "atcpbin
doesn't start".

## What was measured

- The Dell is up: `ping 192.168.1.60` → `2 packets transmitted, 2 received, 0% packet loss`.
- The host is still the address the Dell dials: `enp12s0 UP 192.168.1.81/24`.
- The firewall allows the Dell: `9292/tcp ALLOW IN 192.168.1.60` and
  `9192/tcp ALLOW IN 192.168.1.60 # spike bulk dial-back (Dell e6320)`.
- The Dell's agent did start and dial: the nft rule
  `ip saddr 192.168.1.60 tcp dport 9292 counter packets 82 bytes 5248 accept` had counted
  82 packets, and the count did not move over the next 20 s — it tried, was refused, and
  gave up.
- Nothing listened on 9292 (`ss -ltnp` showed no 9292 or 9091 listener).
- The server is a systemd **user** service, `spike-dell.service`:
  `ExecStart=/usr/bin/python3 build/vm/spike/spike_server.py serve --port 9292 --bulk-port 9192 --spool build/dellvm/spool --pairs build/dellvm/spool/pairs.json`
  (WorkingDirectory `/home/miller/Work/Opencode`, log `build/dellvm/spike.log`,
  `Restart=on-failure`, enabled). Status:
  `Active: inactive (dead) since Sat 2026-12-19 11:52:15 CET`,
  `Main PID: 1374 (code=killed, signal=TERM)`, after `Duration: 22h 47min 37.891s`.
- The last log lines before the stop are a job failing
  (`FAIL  (TimeoutError: timed out in recvn 0/4 bytes received)`) and
  `[rpc] dropped stale reply id=393 type=exec_result (waiting for id=394)`.

## Cause

The Dell side is fine. The host's spike server was stopped with SIGTERM at 11:52:15, before
the Dell reboot. `Restart=on-failure` does not restart a unit stopped by SIGTERM, so nothing
brought it back. What sent the SIGTERM was not found (the user journal only shows the
stop's accounting line).

A first diagnosis in the same session blamed a tmux session lost in a host reboot; that was
wrong — the service had been running since 2026-12-18 13:04.

## Fix

`systemctl --user start spike-dell.service`, check `ss -ltnp | grep 9292`, then reboot the
Dell (or rerun its agent) so it dials again. The agent gives up after its dial attempts,
so starting the server alone does not bring an already-booted Dell back.
