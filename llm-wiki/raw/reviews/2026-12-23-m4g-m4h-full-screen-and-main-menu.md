# Full screen, the main menu, save slots and changeable keys (M4g, M4h): decisions, build and Dell runs

> Source: the Kitty Claude Code session, 2026-12-23; build/m4g and build/m4h (gitignored)
> Collected: 2026-12-23
> Published: 2026-12-23

Written in the session itself, not dispatched.

## Owner decisions (2026-12-23)

- "Full screen by default": one screen for the whole game, a window as an option.
- "hide the mouse pointer on AROS, but we need a way to access the menu and settings"; then an
  "ESC: MENU" hint; then a background behind the menu.
- The proposed main menu, accepted with "Build it": Continue, Load game, New game, Controls, Settings,
  Quit game; three slots; saving stays automatic, so there is no Save button; the keys can be changed.

## Decisions as built

- D255: full screen is the default. AROS opens its own borderless screen in Workbench's mode and falls
  back to a window; `--windowed` and the Display setting (`Kitty/Display`) choose a window. The design
  gives each room a Screen; this is one Screen, and its title bar is hidden (on 1366x768 it would shrink
  the L1 picture from 3x to 2x).
- D256: a player's run has no end of its own; the menu's Quit ends it.
- D257: when the game is behind by more than one tick it draws only the last one.
- D258: the menu takes the mouse; the right button opens and closes it. The pointer is hidden while
  playing full screen and shown in the menu.
- D259: "ESC: MENU" shows for the first four seconds of a room, until the menu has been opened once.
- D260: Kathy, in the era's style, behind the menu: `data/menu/l1..l4.ksplash`, read when the menu first
  opens; a missing file leaves the black background.
- D261: six keys can be changed (up, down, left, right, fire, restart), saved as raw codes in
  `Kitty/Keys`. A used key trades places. In the menu the arrows, Space and Esc always work. On AROS
  the key names come from keymap.library.
- D262: three saved games: `Saves/Kitty`, `Saves/Kitty2`, `Saves/Kitty3`; `Saves/current` names the one
  played last. Saves from M4f are slot 1.
- D263: the menu's pages. Load and New appear only while a chapter plays. New game asks before it starts
  a used slot over, with "keep" chosen first. A damaged slot does not load.

## Checks on Linux

- `CENSUS gates=10 pass=10 fails=0 blocked=0` on the committed patch, with the three round gates
  (M4f, full screen, main menu). aros_lint 0 ERR; archguard on src 0 ERROR.
- Broken copies: the main-menu gate caught five of six; the sixth (the menu lets a damaged slot be
  chosen) is stopped by the game's second check, and a unit test covers it.
- Every menu page looked at in L1 to L4.

## On the Dell (E6320, 1366x768, llvmpipe)

- Full screen, switching to a window and back, Left Amiga+M, Quit and a saved Display setting work.
- Speed, 300 ticks each: default look 34 fps in a window (320x256) and 32 full screen; L4 look 19 and 12.
- The mouse menu, the hint and the background in all four eras work.
- Main menu: every page shows; key names are right. Room 1 won in slots 1 and 2; the next start went on
  with slot 2 at room 2; slot 1 loaded. Restart moved to T worked, also after a new start; Defaults put
  R back. `validation_messages=0`.
- One run had two extra open/close pairs of the menu. Two full repeats of the same steps and a run that
  asked the start-over question five times were right, and with every key logged none was lost or
  doubled. Cause unknown; a person pressing Esc there would explain it.

## Open

- Nobody has confirmed by eye that the pointer is hidden on the Dell; captures never show it.
- The first start after a restart of the Dell lost about 7 seconds of game time; cause unknown.
- L2 and L3 look small on the Dell: they scale in whole steps only.
- Not tested: a physical keyboard, the fallback to a window, a damaged save and saves on the hard disk on
  AROS, changed keys after a reboot, the Vulkan4AROS driver.
- On Linux, changed keys and settings last until the game quits.
- A joystick cannot open the menu or play yet.
