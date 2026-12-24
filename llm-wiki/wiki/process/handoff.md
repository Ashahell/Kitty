# Handoff: start here

> Sources: Kitty session handoff, 2026-12-24
> Raw: [Session handoff](../../raw/process/2026-12-24-session-handoff.md)
> Updated: 2026-12-24

## Overview

One page for a new session. It holds the state, what comes next, and the rules that are easy to miss. Replace its
contents at the next handoff; the details live in the linked pages.

## State

- The game is playable from start to end of what exists: Chapters 1 to 4, a 3D hub, a main menu, three saved games,
  changeable keys, full screen. Chapters 1 and 2 are flat, 3 and 4 are in 3D.
- M4m is on `main` and works on the Dell. M4n (hints in the rooms, D283 and D284), M4o (every tap is a step, gliding, D285 and D286) and M4p (Backspace rewinds, D287) came after it and have not run there yet. See [M4 implementation status](m4-implementation.md).
- No dispatch is running. The next free decision number is D288.

## Next

Proposed order; none of it is approved yet.

1. **Arrow keys in 3D.** The owner tries them first; this plays Chapter 1 in 3D. The right arrow moves Kitty down and right on the screen.

   ```bash
   cd ~/Work/Kitty && VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.json build/linux/kitty --windowed --iso --look build/look/l3.lookbin --chapter data/chapters/ch1.chapter --save-root /tmp/kitty-keys
   ```

2. **Speed of look 4**, the slowest on the Dell ([record](../../raw/reviews/2026-12-24-m4m-on-the-dell.md)).
3. **Artwork** for the hub and the 3D rooms, which are plain blocks.
4. **Chapter 5 and the finale.**

Questions for the owner are in [open questions](open-questions.md).

## Rules from the owner

- Reply short and plain, without the reasoning. Use the relevant skills, this wiki and the Vulkan4AROS wiki.
- Commit and push only when asked. Record each push in the wiki at once; that commit waits for the next push
  ([practice](wiki-branch-practice.md)).
- Ask before every Dell run, and separately before a reboot.
- The owner picks the model for each dispatch.

## Dispatching

- Use `tools/h2/h2_dispatch_launch.sh`; it runs `tools/gates.sh` on the result, and the round's own gate script if
  there is one. Lessons: [Opencode dispatch lessons](opencode-dispatch-lessons.md).
- Briefs, gate scripts and `_dell_commands.md` are in `Docs/Development/dispatch/`. Git ignores `Docs`, so they exist
  only on this machine; the briefs are copied to `raw/dispatch/`, the gate scripts are not.
- **Local model:** its server must be started again (`scripts/basalt_serve.sh` in Vulkan4AROS). Check which model it
  serves first: `--model basalt/glimmer` takes the place of `basalt/qwen4`,
  and only when the owner's request names Basalt (owner, 2026-12-24, relayed by the Vulkan4AROS session). Every other
  dispatch keeps the launcher's default, `nvidia/stepfun-ai/step-5-preview`.

## Traps

- **Dell, before a run:** on 2026-12-24 it was left with the Vulkan4AROS driver (`v4a.hidd`) loaded. A run on the software
  renderer then needs a reboot first; check which driver is loaded and ask the owner.
- **Dell:** it is shared with the Vulkan4AROS sessions. Ask them first, check the spool is empty, delete only your own
  folder in `RAM:`, and say when you are done. Never fill its memory or run `Avail FLUSH`: only the owner can reset
  it. See [Verification and CI](verification-and-ci.md).
- **Linux tests:** draw with lavapipe only, never on the NVIDIA card. `kitty` without options plays full screen; use
  `SDL_VIDEODRIVER=offscreen` in scripts.
- **Gates:** `tools/gates.sh` tests the last commit. For uncommitted work, stage new files with `git add -N`, write
  `git diff --binary HEAD` to a file and pass it with `--patch FILE`.
- **AROS builds:** source `Docs/Development/aros-env.sh` first.

## See Also

- [Kitty project overview](../project/kitty-project-overview.md)
- [M4 implementation status](m4-implementation.md)
- [Open questions](open-questions.md)
