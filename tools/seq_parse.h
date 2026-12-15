#pragma once
// tools/seq_parse.h — the .kseq grammar (M3e D140), in room_parse's style:
// line-numbered Guru errors, one on the first failure, then false. Host tools
// only; the runtime never parses. The room is an ordinary room file, compiled
// with room_compile_file (its own Guru line stands on a room refusal).
#include <cstddef>
#include "seq.h"

// Parse + validate into a SeqDef (the definition carries the input log's
// lines; the room is compiled by the caller, from def.room). On any schema
// failure prints "Software Failure. <file>:<line>: <message>" and returns
// false [C26].
bool seq_parse_file(const char* path, SeqDef* out);