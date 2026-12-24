# M4p: a key for the rewind

> Source: the Kitty Claude Code session, 2026-12-24
> Collected: 2026-12-24
> Published: 2026-12-24

The owner asked to "continue with the rewind key" of the handoff, which proposed Backspace, changeable like the others.
The length of a step was not in the proposal; one second is the session's choice.

## Decision

- D287: Backspace goes one second (50 ticks) back in a room. Each press is one step and a held key counts once. It
  works while recording (the recording is dropped, D280), after a loss and after a win; a win that was saved stays
  saved. It does nothing in the hub, behind the menu, or in a replay of a log. The key is the seventh row of CONTROLS.

## What else it needed

- The ring had no keyframe before tick 25, so a rewind could not reach the room's start, and did nothing in the first
  half second. `session_load_room` now stores one at tick 0. World hashes are unchanged.
- `session_rewind` forgets the step and the taps under way (D285), or Kitty would walk on in the undone direction.
- `Kitty/Keys` holds seven codes. Six codes, from before, are still accepted: REWIND gets Backspace, or a free default
  key when the player already uses Backspace.
- CONTROLS has nine rows, 11 pixels apart, to stay clear of the hints below.

## Checked

All 9 project gates with the patch, AROS build and aros_lint included; hashes, frames and replays unchanged. A new live
gate with injected keys (`m4p_rewind_gates.sh`), and those of M4h, M4n and M4o. In t-fuzz's first rooms no rewind is
refused as too old any more.

A trap: in the live gate scripts the runs are background subshells, so `fail` setting `bad=1` there is lost and the
script can print PASS after a FAIL. The M4p and M4o scripts now also touch a file; M4n's does not yet.

Not run on AROS yet, and not looked at on screen: the nine CONTROLS rows were checked by t-menu only.
