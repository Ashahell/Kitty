# Fork/Join at M2 vs "M1 on AROS unchanged" — settled: a stale AGENTS.md line

> Source: the owner's decision message in the Kitty session, 2026-12-13, replying to the
> standing open question in `wiki/process/open-questions.md` ("Fork/Join at M2? (2026-12-09)").
> The AGENTS.md line it supersedes is recorded verbatim in
> [2026-11-13-agents-md.md](2026-11-13-agents-md.md) line 22:
> "**Fork/Join (clone replay) is the riskiest subsystem.** Build it at M2 with determinism
> guarantees — fixed timestep, seeded RNG, replay validation — before anything grows around it."
> Collected: 2026-12-13
> Published: 2026-12-13

# The owner's decision (verbatim)

Decided 2026-12-13.

I recommend treating this as a stale AGENTS.md line, not a real disagreement. Follow the
design for M2, and make the session-level fork wiring the first slice of M4, ahead of the
Fork/Join chapters and the Marchers.

AGENTS.md's intent is already met. It wants the riskiest system built early "with determinism
guarantees … before anything grows around it". The deterministic core exists: clone replay in
sim/, inputs-only ForkRec, and the fork base plus fork recording in snapshot/ with its tests.
M1 built it on Linux, and M2 showed hash equality on AROS. So in substance "Fork/Join at M2"
happened; only the player-facing flow is missing.

Reopening M2 would cost more than it buys. M2 is closed and was deliberately "M1 on AROS
unchanged". The vertical slice (M3, Chapter 1) doesn't use Fork/Join.

M4 is where it's first needed, so it goes first there. An M4a slice would cover:

Wiring: the player's FORK/JOIN through snap_fork_begin/put/end.
Gates:
Hash equality across fork, then rewind across the fork point, then join, on Linux and AROS.
A known-bad flipped-bit log, which must fail.
A solver check on one fork room.
It has to land before anything is built on top of it.

The Marchers probably aren't blocked by it. The GDD says they reuse the clone/task
simulation, and the delta doc gives them one flowfield per job site. Neither needs
player-recorded forks. I haven't confirmed this in the code, so the M4 dispatch should check
it rather than assume it.

To settle it, change the AGENTS.md line to something like: "Fork/Join's deterministic core
ships at M1 (verified on AROS at M2); session wiring is M4's first slice with its own
determinism gates." Then close the item in the wiki's open questions.
