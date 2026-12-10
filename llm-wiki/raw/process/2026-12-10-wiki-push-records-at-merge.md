# Owner decision: wiki-branch pushes are recorded once, at the merge

> Source: owner decision in the Kitty M2b session, 2026-12-10
> Collected: 2026-12-10
> Published: 2026-12-10

`wiki-m2a-commit` was pushed at `71e6c09`, `7fd2dbf` and `96526f9`, and each push was then
recorded in the wiki. Each record is a new commit made after the push, so the branch was again
1 commit ahead of `origin/wiki-m2a-commit` (`[ahead 1]`) after every record, and the next push
needed a record of its own.

Owner decision, 2026-12-10: single pushes of a wiki branch are no longer recorded. When the branch
merges into `main`, one note lists all of its pushes. Pushes of code commits are still recorded
when the owner asks.

State at the decision: `bcad436` ("Wiki: wiki branch pushed at 96526f9") is on `wiki-m2a-commit`,
not pushed; it goes up with the merge, which waits until M2b has run because the M2 prompt pins
`main`.
