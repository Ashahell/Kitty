# Harness2 or a plain run: which dispatch fits a Kitty round

> Source: owner decision and the Harness2 sandbox work in ~/Work/Opencode (branch `h2-safe-install`, commits `42c5ef9`, `c1a1fd6`), 2026-12-10
> Collected: 2026-12-10
> Published: 2026-12-10

Harness2 runs on a repo only through `tools/h2/h2dispatch.sh` in ~/Work/Opencode. It clones the
repo into a temporary run directory and runs OpenCode under bubblewrap: the root read-only, only
the run directory writable, a private `/tmp`, the credential stores hidden, and (since `c1a1fd6`)
`/run/user/<uid>` and the system D-Bus socket hidden. It hands back `changes.patch` for the owner
to review and apply; it never writes the real repo.

The user-bus hole: before `c1a1fd6`, `systemd-run --user --quiet --wait touch
/home/miller/.h2-escape-test` inside the sandbox returned `rc=0` and created the file. Live after
the fix, the agent's `systemd-run --user` failed with `Failed to connect to user scope bus via
local transport`.

What follows for Kitty rounds:

- A host-only round (M2a-style: edits, `make`, host tests) fits Harness2: everything it needs is
  in the clone, and the patch comes back for review.
- A round that boots lane l0025 (M2b) cannot run under it. `tests/aros/lane_run.sh` stops the
  lane with `systemctl --user stop l0025-qemu`, boots through
  `$VK/scripts/lane_l0025_boot.sh`, spools to `$HOME/Work/lanes/l0025/spool`, and needs
  `/dev/kvm`. The sandbox blocks the user bus and every write outside the run directory, and
  opening the bus again would undo the escape fix.
- Owner decision, 2026-12-10: M2b runs as a plain OpenCode run (`opencode run`, same session as
  M2a) with `BOOTS GRANTED: 3`; Harness2 waits for host-only work.
