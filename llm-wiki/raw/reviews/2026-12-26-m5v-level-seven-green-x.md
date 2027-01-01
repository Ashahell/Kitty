# M5v: Level Seven, the green x and a longer rest

> Source: this session, 2026-12-26, after the owner: "Start on Level Seven / I light up the cross at the right moment and lengthen the rest after a catch"
> Collected: 2026-12-26
> Published: Unknown

- Why: the owner won with one life left; eight of nine walls missed, and twice the boss had them again about three seconds after going back
  ([M5t](2026-12-26-m5t-her-outline.md)).
- **D345, the green x:** while Kathy stands at a door and its wall would hit the boss, the door's x turns green and the bottom line says
  "now! fire!"; until then it says "fire when the x turns green". `sim_boss_aim` uses the same test as the hit (`boss_near`).
  - Before a boss the asked x only blinks white; its cell no longer fills red, so that filled means "now". Other rooms are as they were (D331).
  - FIRE counts a tick after it is pressed, so green is 0.02 s off at both ends. Green lasts 0.7 s at first, less after each hit.
    Pressed 0.3 s after it turned, the first wall hits.
  - The second page before the fight says it.
- **D346, the long rest:** when she goes back after a catch, or by Backspace once it got away, the boss rests 4 s in its lair, not 1.5
  (`BOSS_LONG_REST`). After a hit or a daze it is still 1.5 s. Measured standing still at the first door: caught again 6.7 s after going
  back; by the shorter rest that was 4.2 s.
- The room, the guard, the boss's speed, the pounce and both ways to win are unchanged.
- **Played by the owner on 2026-12-26: won with six lives left** (one the time before). First wall hit, and the pounce on the dazed boss
  worked, both for the first time by hand. Four of six walls missed; caught three times, never again within eight seconds.
- **Open, a shortcut:** the last wall missed, the boss caught her, and going back put the boss in its lair with that wall undone.
  Dropped again at once, it shut the boss in and won. Proposed: after going back the doors work only once the boss has left its lair.
- Checks: t-session (green against the hit at 200 moments, not green away from the door, the rest); m5q has a run "rest" (green in the
  picture, at least 280 ticks until the next catch). Nine gates 9 of 9; live gates M4g to M4l, M4n, M4o, M4p, M5g, M5j, M5q pass; M4m not
  run. AROS build passes, aros_lint 0 ERR 0 WARN. Not run on AROS or the Dell. **Not played by hand yet.**
- Test folder: `build/play-seven`, at Level Seven with nine lives. `build/play-boss` keeps the owner's win.
- The next free decision number is D347.
