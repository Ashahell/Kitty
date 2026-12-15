# Wiki branch practice

> Sources: Wiki branches pushed, 2026-12-10; Wiki branch pushed at 71e6c09, 2026-12-10; Wiki branch pushed at 7fd2dbf, 2026-12-10; Wiki branch pushed at 96526f9, 2026-12-10; Owner decision on push records, 2026-12-10; Wiki branch pushed at 1793d86, 2026-12-10; Wiki branch pushed at 1432442, 2026-12-10; Owner decision to record every push, 2026-12-10; Wiki branch pushed at 7561907, 2026-12-10; Wiki branch pushed at 4d59ef6, 2026-12-10; Wiki branch pushed at 6238f5e, 2026-12-10; Wiki branch pushed at 5fe7e1a, 2026-12-10; Wiki branch pushed at 5677ac4, 2026-12-10; Wiki branch pushed at 5613ab3, 2026-12-10; Wiki branch pushed at e8a5fd6, 2026-12-10; Wiki branch pushed at 692b4d0, 2026-12-10; Wiki branch pushed at f184044, 2026-12-10; M2b fourth run and commit (merge), 2026-12-10; main pushed at edf751b, 2026-12-10; main pushed at 61750ff, 2026-12-10; main pushed at 07fb74c, 2026-12-10; main pushed at 4e75ff2, 2026-12-10; main pushed at 7406e89, 2026-12-10; main pushed at f95d596, 2026-12-10; main pushed at 7e69930, 2026-12-10; main pushed at 46666fc, 2026-12-10; main pushed at d326ef3, 2026-12-10; main pushed at e37835d, 2026-12-10; main pushed at c3e17fd, 2026-12-14; main pushed at 3215731, 2026-12-14; main pushed at 9ce4f1d, 2026-12-14; Owner decision on record-only pushes, 2026-12-14; main pushed at 8d4ea7d, 2026-12-14; main pushed at 0cb08cb, 2026-12-14; main pushed at 37c3532, 2026-12-15; main pushed at fcf8746, 2026-12-15; main pushed at 1457ee4, 2026-12-15; main pushed at 12a122a, 2026-12-15
> Raw: [Wiki branches pushed](../../raw/process/2026-12-10-wiki-branches-pushed.md); [Pushed at 71e6c09](../../raw/process/2026-12-10-wiki-branch-push-71e6c09.md); [Pushed at 7fd2dbf](../../raw/process/2026-12-10-wiki-branch-push-7fd2dbf.md); [Pushed at 96526f9](../../raw/process/2026-12-10-wiki-branch-push-96526f9.md); [Push records at the merge](../../raw/process/2026-12-10-wiki-push-records-at-merge.md); [Pushed at 1793d86](../../raw/process/2026-12-10-wiki-branch-push-1793d86.md); [Pushed at 1432442](../../raw/process/2026-12-10-wiki-branch-push-1432442.md); [Record every push](../../raw/process/2026-12-10-record-every-push.md); [Pushed at 7561907](../../raw/process/2026-12-10-wiki-branch-push-7561907.md); [Pushed at 4d59ef6](../../raw/process/2026-12-10-wiki-branch-push-4d59ef6.md); [Pushed at 6238f5e](../../raw/process/2026-12-10-wiki-branch-push-6238f5e.md); [Pushed at 5fe7e1a](../../raw/process/2026-12-10-wiki-branch-push-5fe7e1a.md); [Pushed at 5677ac4](../../raw/process/2026-12-10-wiki-branch-push-5677ac4.md); [Pushed at 5613ab3](../../raw/process/2026-12-10-wiki-branch-push-5613ab3.md); [Pushed at e8a5fd6](../../raw/process/2026-12-10-wiki-branch-push-e8a5fd6.md); [Pushed at 692b4d0](../../raw/process/2026-12-10-wiki-branch-push-692b4d0.md); [Pushed at f184044](../../raw/process/2026-12-10-wiki-branch-push-f184044.md); [Merged as 49b746e](../../raw/reviews/2026-12-10-m2b-fourth-run-committed.md); [main pushed at edf751b](../../raw/process/2026-12-10-main-push-edf751b.md); [main pushed at 61750ff](../../raw/process/2026-12-10-main-push-61750ff.md); [main pushed at 07fb74c](../../raw/process/2026-12-10-main-push-07fb74c.md); [main pushed at 4e75ff2](../../raw/process/2026-12-10-main-push-4e75ff2.md); [main pushed at 7406e89](../../raw/process/2026-12-10-main-push-7406e89.md); [main pushed at f95d596](../../raw/process/2026-12-10-main-push-f95d596.md); [main pushed at 7e69930](../../raw/process/2026-12-10-main-push-7e69930.md); [main pushed at 46666fc](../../raw/process/2026-12-10-main-push-46666fc.md); [main pushed at d326ef3](../../raw/process/2026-12-10-main-push-d326ef3.md); [main pushed at e37835d](../../raw/process/2026-12-10-main-push-e37835d.md); [main pushed at c3e17fd](../../raw/process/2026-12-14-main-push-c3e17fd.md); [main pushed at 3215731](../../raw/process/2026-12-14-main-push-3215731.md); [main pushed at 9ce4f1d](../../raw/process/2026-12-14-main-push-9ce4f1d.md); [Record-only push exception](../../raw/process/2026-12-14-push-record-exception.md); [main pushed at 8d4ea7d](../../raw/process/2026-12-14-main-push-8d4ea7d.md); [main pushed at 0cb08cb](../../raw/process/2026-12-14-main-push-0cb08cb.md); [main pushed at 37c3532](../../raw/process/2026-12-15-main-push-37c3532.md); [main pushed at fcf8746](../../raw/process/2026-12-15-main-push-fcf8746.md); [main pushed at 1457ee4](../../raw/process/2026-12-15-main-push-1457ee4.md); [main pushed at 12a122a](../../raw/process/2026-12-15-main-push-12a122a.md)
> Updated: 2026-12-15

## Overview

How wiki changes reach `main` while an OpenCode round pins it.

## Rules

- **A pinned `main` gets no wiki commits.** While a dispatch prompt pins `main` (the M2 prompt
  pins it for M2b), wiki work goes on a side branch, here `wiki-m2a-commit`, and merges after the
  round has run.
- **Every push is recorded at once** (owner decision, 2026-12-10, "Record every push"),
  wiki-branch pushes included. A record commit is made after its push and waits for the next push.
- **Exception: a push of only push-record commits gets no record** (owner decision, 2026-12-14,
  "Yes, add exception"). Those record commits are listed in the record of the next push that
  carries other work. This ends the push → record → push loop.

> **Status: Outdated** (2026-12-10)
> The rule below was replaced the same day by "Record every push" (Owner decision to record every push, 2026-12-10).

- **Pushes are recorded once, at the merge** (owner decision, 2026-12-10). Recording each push of
  a wiki branch made a new commit after the push, so the branch was `[ahead 1]` again every time
  and the next push needed its own record. When the branch merges into `main`, one note lists all
  of its pushes. Pushes of code commits are still recorded when the owner asks.
- **Pushes so far** of `wiki-m2a-commit`: `71e6c09`, `7fd2dbf`, `96526f9`, `1793d86` (it carried
  `bcad436`), `1432442`, `7561907` (it carried `ad8a241`), `4d59ef6`, `6238f5e`, `5fe7e1a`, `5677ac4`, `5613ab3`, `e8a5fd6`, `692b4d0` (it carried `82d1ac0`; Vulkan4AROS `wiki-l0025-diskless` pushed at `919920da` with it), `f184044`, each recorded at once.
- **Merged** (2026-12-10): after M2b passed, `wiki-m2a-commit` merged into `main` as `49b746e`
  (carrying the unpushed `06d3c14` and `ad5a7a1`), pushed, and deleted locally and on origin.
  With no prompt pinning `main`, wiki commits go straight on `main`.
- **Pushes of `main` since the merge:** `edf751b` (it carried the wiki record `c4ee8a9`), `61750ff` (it carried `5b8bf38`, `b39a2ce`, `0b559fc`, `48a2f64`), `07fb74c`, `4e75ff2` (it carried `9c70df2` and the M3a commit `4e75ff2`), `7406e89`, `f95d596`, `7e69930`, `46666fc`, `d326ef3` (it carried `1765eb5` and the M3 status `d326ef3`), `e37835d` (it carried `be0de4c` and the Dell run record `e37835d`), `c3e17fd` (2026-12-14: nine commits, M3c `3968aa0` and M4a `18d6904` among them), `3215731`, `9ce4f1d`, `8d4ea7d` (it carried `66391c9` and the exception `8d4ea7d`), `0cb08cb` (the Kitty Harness2 launcher), `37c3532` (2026-12-15: M3b applied as `37c3532`, with `22ad5f0`, `7644776`, `c55703b`, `73f00f3`, `b8644af`), `fcf8746` (the M4c dispatch record), `1457ee4` (M4c `dd43462`, r43's replays `161f5cf`), `12a122a` (it carried `a2ab180`, the run_m2.aros fix `184d033` and the Dell record `12a122a`), each recorded at once.

## See Also

- [M2 implementation status](m2-implementation.md)
