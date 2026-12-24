# Saves and settings

> Sources: Engine design rev 5, 2026-10-30; M3a Harness2 run and commit, 2026-12-10; M3b host prompt, 2026-12-10; Engine design sources rev 5, 2026-10-30; Engine design rev 3 critique, 2026-10-29; Vulkan4Aros source checks, 2026-10-30; Owner settings-menu decision, 2026-12-18; Basalt rounds and state after M4l, 2026-12-24; Full screen and main menu, 2026-12-23
> Raw: [Engine design rev 5](../../raw/engine-design/2026-10-30-engine-design-rev5.md); [Sources rev 5](../../raw/engine-design/2026-10-30-engine-design-sources-rev5.md); [Rev 3 critique](../../raw/reviews/2026-10-29-engine-design-rev3-critique.md); [VK source checks](../../raw/platform/2026-10-30-vulkan4aros-source-checks.md); [M3a run](../../raw/reviews/2026-12-10-m3a-harness2-run-committed.md); [M3b host prompt](../../raw/dispatch/2026-12-10-m3b-host-prompt.md); [Settings menu decision](../../raw/project/2026-12-18-settings-menu-decision.md); [Basalt rounds and state after M4l](../../raw/process/2026-12-24-basalt-rounds-and-state-after-m4l.md); [Full screen and main menu](../../raw/reviews/2026-12-23-m4g-m4h-full-screen-and-main-menu.md)
> Updated: 2026-12-24

## Overview

Saves are a visible directory tree, `PROGDIR:Saves/Kitty/v1/`, that players can copy and trade. The tree holds two progress slots, `current/`, `replays/` and `prefs.envarc`. Settings are literally `ENV:`/`ENVARC:` variables. The content is byte-identical between AROS and Linux.

## Two-slot save

- `progress.a`/`progress.b`, plus a generation counter and a checksum; the newest valid slot is loaded.
- "Inferred from the handler sources: `Rename` onto an existing destination fails with `ERROR_OBJECT_EXISTS`, raised by the filesystem handler, not by `rom/dos/rename.c`; saves therefore use two slots instead of replace-by-rename."
- The evidence: `fat/ops.c:574` and `afs/filehandles2.c:503` both return `ERROR_OBJECT_EXISTS`, while `rom/dos/rename.c` has 0 occurrences. The `dos.md` autodoc says only "DOSTRUE or DOSFALSE. IoErr() provides additional information on DOSFALSE." This is inferred, not runtime-verified.
- "A `current/` that fails to load is discarded with a log line; progress loads from the newest valid slot."
- A malformed file gets a Guru-style report and the load is refused; there is never a partial load.

> **Status: Outdated** (2026-10-29)
> Revision 3's [S88] put into the `dos.md` autodoc a sentence about `ERROR_OBJECT_EXISTS` that the autodoc doesn't contain, and called the claim "verified at M0". Revision 4 replaced it with the handler-source citation ([S90]).

## Implementation (M3)

- M3a (`4e75ff2`) built the two-slot codec: six ASCII lines starting `KSAVE 1`, an FNV-1a 64 `sum`, `sv_pick` taking the newest valid slot, and `sv_save` writing the other one.
- Two gaps remain for M3b: no code creates `Saves/Kitty/v1/`, and the path join gives `PROGDIR:/Saves` on AROS, which is the parent of the program's directory. M3b (dispatched 2026-12-10) adds `pl_make_dir`/`pl_delete_file` and a join that adds no `/` after a root ending in `:` or `/`. See [M3 implementation status](../process/m3-implementation.md).

## Settings

`settings/` reads and writes through the `platform/` ENV API. Setting `ENV:Kitty/Renderer` to `lavapipe` forces the renderer tier. On Linux the values live under `~/.config`.

**Owner decision, 2026-12-18 ([record](../../raw/project/2026-12-18-settings-menu-decision.md)):**
"We shouldn't optimize for the Dell." L4 ships at its full profile, and performance becomes the
player's choice through graphics settings (fog on or off, point lights 0 to 4, resolution full or
reduced). A setting only lowers the current look's profile, never raises it. Settings stay
`ENV:`/`ENVARC:` variables, and "the game UI should also allow the user to change settings, from a
menu": an in-game settings menu edits the same variables, with the simulation paused while it is
open. M3n builds `settings_load` and the three settings; M3o the font, UI text and the menu.

## As the game has it (M4f to M4h, 2026-12-23)

- **Three saved games** (D262): `Saves/Kitty`, `Saves/Kitty2`, `Saves/Kitty3`, each with the two-slot save above;
  `Saves/current` names the one played last. Saving is automatic, and a damaged save does not load.
- **Settings:** `Kitty/Fog`, `Kitty/PointLights`, `Kitty/Resolution`, `Kitty/Display` (full screen is the default,
  D255) and `Kitty/Keys` (seven keys as raw codes, D261 and D287; six are still accepted).
- **Open:** on Linux, changed keys and settings last until the game quits. On AROS, a damaged save and saving to the
  hard disk are untested. See [the record](../../raw/reviews/2026-12-23-m4g-m4h-full-screen-and-main-menu.md).

## See Also

- [M3 implementation status](../process/m3-implementation.md)
- [AROS platform facts](../platform/aros-platform-facts.md)
