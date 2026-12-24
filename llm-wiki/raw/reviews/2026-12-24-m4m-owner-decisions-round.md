# M4m: the owner's four decisions built (D279 to D282)

> Source: Kitty Claude Code session, 2026-12-24
> Collected: 2026-12-24
> Published: 2026-12-24

Built by Claude in the session, not dispatched. Not run on AROS yet; the AROS build passes aros_lint with 0 ERR.

- **D279, full height:** `look_blit_rect` stretches a 512-line picture to the size that fits when whole steps would
  leave it under 7/8 of that. On 1366x768 looks 2 and 3 now show 960x768. 1280x1024 and 1920x1080 keep whole steps.
  Look 1 always keeps whole steps.
- **D280, rewind:** the old rewind replayed only the input log, so joins, forks and the player's verbs (jump, Forbid,
  mutex claim, Cancel) were lost. The Session now keeps a journal of 512 events and 40 joins with their threads, in
  fixed arrays. It makes no system call, so nothing in it is specific to AROS or Linux. Events that followed the
  target tick are not applied. A press that is down at the rewind is spent. A rewind past the oldest keyframe is
  refused and leaves the oldest World held.
- The random-play test now rewinds after joins too, compares the World, then plays the same keys on and compares the
  end. No failure in 23 rooms at 300 plays each, nor with the player's gestures on (22 rooms).
- The game has no key for rewind yet. Only the tests call it.
- **D281, counted gate:** `GATE id forkjoin pos=x,y n=N`, N from 1 to 4. The gate is open while at least N live clones
  stand on it, whatever other clones do. Without `n=` nothing changes. A room with such a gate gives each fork its own
  clone slot. One mark per clone shows over the gate: red while missing, green when there.
- New room `r34_join_two`, the fourth of Chapter 3: two clones, minimum 164 ticks. A saved game that had finished
  Chapter 3 now has one room left there, so Chapter 4 is closed until it is won.
- **Solver:** two recordings made it run for minutes. It now counts the ticks the missing clones still cost, and skips
  threads too long for the time limit before simulating them. r34 solves in 0.2 seconds; the minimum of every other
  room, its log and its hash are unchanged.
- **D282, hub:** `iso_hub` draws the square, four different buildings (clock tower, shop, well, gate), the residents
  and Kitty. Closed buildings are dark, finished ones have a green roof, and a mat marks the cell to stand on.
- **Found on the way:** `kitty-hash` crashed when `Session` grew, because the Makefile did not rebuild it, and the
  replay script then wrote empty hashes. It is rebuilt now when a header changes, and its Session is off the stack.
- **Checks:** 9 of 9 project gates; the eight live gates M4e to M4l, of which M4i to M4l were updated for the 3D hub,
  the new room and the new link list; 11 broken copies, all noticed by the tests (two only after tests were added).
