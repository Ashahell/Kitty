# Rooms set aside until the MUTEX round

`r24_mutex`, `r25_mutex_two` and `r35_sema` were built for Opencode's M5 gate-verb rule (fire next
to a MUTEX/SEMAPHORE gate claims or passes it). The owner removed that rule on 2026-12-20: it
contradicted the GDD (a semaphore lets threads pass by walking through) and changed the M1 rooms.

They stay here, outside `tests/rooms/` and the replay corpus, until the MUTEX round designs the
GDD's Lock Pedestals (cells you stand on, claim and release through the input log, a two-lock
deadlock room). Rebuild them then; their replays here were recorded against the removed rule.

M3u (2026-12-22) built the Lock Pedestals and rebuilt the first two as `tests/rooms/r24_lock` and
`tests/rooms/r25_two_locks`. The originals stay here for the record. The two-lock
deadlock room waits for a later round.

M5a (2026-12-25) built the counting semaphore with an exit pad (D293). `tests/rooms/r51_sema_intro`
to `r54_sema_lock` take the place of `r35_sema`, which stays here for the record.
