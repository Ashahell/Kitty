# Owner decision: a push of only push-record commits gets no record

> Source: the owner's messages in the Kitty session, 2026-12-14
> Collected: 2026-12-14
> Published: 2026-12-14

On 2026-12-14 the owner asked three times in a row to "push it"; each push carried only the
previous push record, and each made a new record commit to push. Asked whether to add an
exception, the owner answered: "Yes, add exception".

The exception: a push that carries only push-record commits gets no record of its own; those
record commits are listed in the record of the next push that carries other work. Every other push
is still recorded at once. The last push recorded under the old rule is `3215731..9ce4f1d`
(record `66391c9`).
