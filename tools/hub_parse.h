#pragma once
// tools/hub_parse.h — the .hub grammar (M3d D135), in room_parse's style:
// line-numbered Guru errors, one on the first failure, then false. Host tools
// only; the runtime never parses. The room is an ordinary room file, compiled
// with room_compile_file (its own Guru line stands on a room refusal).
#include "hub.h"

// Parse + validate into a HubDef. On any schema failure prints
// "Software Failure. <file>:<line>: <message>" and returns false [C26].
bool hub_parse_file(const char* path, HubDef* out);