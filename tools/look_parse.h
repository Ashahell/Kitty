#pragma once
// tools/look_parse.h — the .klook grammar (M3f D145), in hub_parse's style:
// line-numbered Guru errors, one on the first failure, then false. Host tools
// only; the runtime never parses (data/look/*.klook is read by the build and
// the tests, and a caller hands LookProfile values to the look module).
#include <cstddef>
#include "look.h"

// Parse + validate into a LookProfile. On any schema failure prints
// "Software Failure. <file>:<line>: <message>" and returns false [C26].
bool look_parse_file(const char* path, LookProfile* out);