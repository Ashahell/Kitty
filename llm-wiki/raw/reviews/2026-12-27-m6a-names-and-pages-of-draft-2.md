# M6a: draft 2's names, pages and notes in Chapters 1 to 5

> Source: this session, 2026-12-27, after the owner: "why is this still the PPC core?" and "Put them in / I change names, pages and C's notes; the rooms stay as they are"
> Collected: 2026-12-27
> Published: Unknown

- **D352:** the game tells Chapters 1 to 5 of [storyline draft 2](../game-design/2026-12-26-storyline-draft-2.md). The rooms are the old ones.
- **Approved by the owner, 2026-12-27:** "Keep this story / I record your approval in the wiki; rooms and their looks stay as they are".

| Chapter | Was | Is | Wakes |
|---|---|---|---|
| 1 | The 68k Core | RAM: and the CPU | Exec |
| 2 | The PPC Core | The Screens | Intuition |
| 3 | The x86 Core | The Beam | Graphics |
| 4 | The ARM Core (DOS) | Behind the Windows | Layers |
| 5 | The SMP Heart (Layers) | The Drawers | DOS |

- Kathy is a small task with the lowest priority, not the first process, and does not sleep in swap space. In the morning somebody outside switches the machine off.
- The components wake up instead of being freed, in the pages and in the village. Deadlock speaks to her after Chapters 1 and 2 (two more pages), and before 4 and 5.
- C's notes: new ones after Chapters 2 and 4 (the cat he drew; his first program), and "it is getting light here" in the last. The three `data/readme` files lose the
  swap partition; the game does not show them.
- The restart lists the components in the order AROS starts them: Exec, Graphics, Layers, Intuition, DOS.
- **Kept out, because the chapter for it does not exist yet or the owner has not decided:** C's "two roads" (Chapter 6) and "fix before anyone sees this"
  (Chapter 7), and Kathy's mistake in Chapter 4 (draft 2, section 9, question 4). The two notes were in the game before.
- **Fact checked:** draft 2 says a task that is not a process can't use files. AROS's `rom/dos/dopkt.c:101` has a way for plain tasks, so the game only says that a process
  is a task that DOS knows. -127 as the lowest useful priority: `rom/exec/settaskpri.c:36`.
- Still old: the hub's places and the looks of the chapters (a foundry, a garden, a stone hall), which were made for the old names.
- Checks: `t-menu` (every page fits in all five looks); most pages looked at in the running game, C's notes after Chapters 1 to 4 only by that test. Nine gates 9 of 9; live gates M4g to M4l, M4n to M4p, M5g, M5j,
  M5q pass (M5g and M5j have a page more to turn, M4l a new village picture: only its caption differs). M4m not run. Builds for AROS, aros_lint 0 ERR; not run there or on the Dell.
