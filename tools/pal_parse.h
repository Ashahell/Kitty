#pragma once
// tools/pal_parse.h — the .kpal grammar (M3h D156), in look_parse's style:
// line-numbered Guru errors, one on the first failure, then false. Host tools
// only; the runtime never parses (data/pal/*.kpal is read by the build and
// the tests, and a caller hands the compiled record to the engine).
#include <cstddef>
#include "look.h"

// Parse + validate into a LookPalette. On any schema failure prints
// "Software Failure. <file>:<line>: <message>" and returns false [C26].
bool pal_parse_file(const char* path, LookPalette* out);