# Rooms set aside until the MUTEX round

`r24_mutex`, `r25_mutex_two` and `r35_sema` were built for Opencode's M5 gate-verb rule (fire next
to a MUTEX/SEMAPHORE gate claims or passes it). The owner removed that rule on 2026-12-20: it
contradicted the GDD (a semaphore lets threads pass by walking through) and changed the M1 rooms.

They stay here, outside `tests/rooms/` and the replay corpus, until the MUTEX round designs the
GDD's Lock Pedestals (cells you stand on, claim and release through the input log, a two-lock
deadlock room). Rebuild them then; their replays here were recorded against the removed rule.
