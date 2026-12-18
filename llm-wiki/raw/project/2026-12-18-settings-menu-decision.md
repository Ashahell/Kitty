# Owner decision: graphics settings and an in-game settings menu, not a Dell-tuned L4

> Source: owner messages in the Kitty session, 2026-12-18
> Collected: 2026-12-18
> Published: 2026-12-18

On 2026-12-18, after the L4 cut ladder ran on the Dell (L4 46.790 ms, cut 2 29.229 ms), Claude
asked which cut L4 should ship with. The owner answered:

> "We shouldn't optimize for the Dell. Can we add settings in the UI to optimize performance?"

and, after Claude proposed the engine-design `settings/` module with graphics settings plus the
GDD's hub Prefs drawer:

> "the game UI should also allow the user to change settings, from a menu"

then "Record and dispatch".

## What this decides

- L4 ships at its full profile (fog, bloom, 4 point lights, 640x512). No cut is chosen for the
  Dell; the three cut profiles stay as measurement and test fixtures.
- Performance is the player's choice, through graphics settings: fog on or off, point lights 0 to
  4, resolution full or reduced. A setting only ever lowers the current look's profile, never
  raises it, so L1-L3 keep their style.
- Settings stay `ENV:`/`ENVARC:` variables (engine design §4.15, GDD v3 "Prefs drawer"), and the
  game also gets an in-game settings menu that edits the same variables.
- This changes GDD v3, which calls the hold-fire pie menu "the only modal UI" and puts settings
  only in the hub's Prefs drawer, edited from the Shell. The settings menu is a second modal UI;
  the simulation pauses while it is open, so replays stay deterministic.

## Plan

- M3n: the `settings/` module (`settings_load`) and the three graphics settings applied to the
  loaded look; host gates only.
- M3o: an original 8x8 font, UI text, and the settings menu (opened with Esc by default), writing
  through `settings_set`.
- The hub Prefs drawer later reuses the menu.
