# M5a: the semaphore rooms and the way into Chapter 5

> Source: the Kitty Claude Code session, 2026-12-25
> Collected: 2026-12-25
> Published: 2026-12-25

Asked by the owner: "start on Chapter 5 and the finale", with [two choices](../project/2026-12-25-chapter-5-semaphore-and-order-decisions.md).
Made by the session itself, not a dispatch. D294, D295 and the hub building are the session's own choices.

## What changed

- **D293, the counting semaphore:** `GATE id semaphore pos=x,y n=1..4 leave=x,y`. Entering takes a place, the exit pad gives
  it back. One place per cat per gate; who has one passes freely. Kitty is blocked by a full gate; a clone waits and uses up
  no line of its recording. A clone that ends or is lost keeps its place. Kitty goes first when both step in the same tick.
  Without `leave=` a semaphore works as before, and no hash of an older room changed.
- **D294, the Fork Pad (GDD v3):** `GATE id forkjoin pos=x,y pad=x,y`. In a room that has one, a recording starts only on
  it. Without it Kitty could walk through the gate first and make her clone behind it.
- **D295, the art of Chapter 5:** the room is cut in four regions along x, in the colours of Chapters 1 to 4, all drawn in
  look 4. Marks over a gate show its places (green free, red taken); the exit pad shows who has one.
- **Four rooms:** r51_sema_intro, r52_sema_return, r53_sema_two, r54_sema_lock (with a lock pedestal).
- **The hub** has a fifth place, "heart", in the middle. It opens when Chapter 4 is done.
- **Makefile:** the hub and flowfield test objects are rebuilt when a header changes; they were stale during this round.

## Checked

- All 9 gates pass (AROS build and aros_lint included). The solver's shortest wins are the PARs: 154, 162, 172 and 190 ticks.
- With the exit pad walled off, r51, r52 and r54 have no solution. For r53 the solver ran out of budget without finding one,
  so there it is not proven. (Shown later that day, in [M5b](2026-12-25-m5b-finale.md).)
- The fuzzer plays the four rooms, 300 plays each, and checks each tick that free and taken places add up to n.
- r51 was won live with injected keys, r52 followed and the win was saved. Vulkan validation: 0 messages.
- M4j, M4n, M4o and M4p pass as they were. M4i, M4k and M4l were changed for the fifth place: a fifth chapter in their small
  games, a Chapter 5 check in M4k, and a new hub picture in M4l that differs only where the new building stands.

## Not done

- The finale room, the warm reboot and the credits: after the owner has looked at this.
- The art bible wants each region at its own resolution (E3). These are only its colours.
- Not played or measured on the Dell.
