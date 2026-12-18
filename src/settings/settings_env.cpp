// settings_env.cpp — M3n D183: the one reader of the three graphics settings,
// through the platform ENV API (engine design rev 5 §4.15: settings are
// literally `ENV:`/`ENVARC:` variables, and "Missing key → default value + log
// once"). Declared in modules.h with the other §3.2 interfaces; settings_set,
// which the M3o menu writes through, is not written here.
//
// Each key is read with pl_env_get. The Linux platform maps Kitty/PointLights
// onto KITTY_POINTLIGHTS (src/platform/linux/plat.cpp), the AROS one calls
// GetVar(key, v, n, 0) (src/platform/aros/plat.cpp), so the same three names
// work on both. An absent or empty variable keeps the default silently; a
// value settings_parse refuses keeps the default and logs one settings_bad
// line, so a typo is visible once and never fatal.
#include <cstring>
#include "platform.h"
#include "rt_fmt.h"
#include "settings.h"

// The three keys settings_parse accepts, in the order they are read. Spelled
// out here as well because settings.cpp's own table is private to it: this is
// the reader, that is the parser.
static const char* const k_keys[3] = { "Kitty/Fog", "Kitty/PointLights", "Kitty/Resolution" };

void settings_load(Settings& s, Plat& p) {
    s = settings_default();
    for (u32 i = 0; i < 3u; i++) {
        char v[64];
        pl_env_get(p, k_keys[i], v, sizeof v);
        if (!v[0]) continue;                      // missing key: the default, silently (§4.15 E)
        if (settings_parse(&s, k_keys[i], v)) continue;
        char line[160];
        rt_fmt(line, sizeof line, "settings_bad key=%s value=%s", k_keys[i], v);
        pl_log(p, line);                          // §4.15 E: log once, keep the default
    }
}
