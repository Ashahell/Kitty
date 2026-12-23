// settings_env.cpp — M3n D183: the one reader of the three graphics settings,
// through the platform ENV API (engine design rev 5 §4.15: settings are
// literally `ENV:`/`ENVARC:` variables, and "Missing key → default value + log
// once"). M3o D188 adds the writer, settings_set, beside it — the one other
// function that touches Plat; both are declared in modules.h with the other
// §3.2 interfaces.
//
// Each key is read with pl_env_get. The Linux platform maps Kitty/PointLights
// onto KITTY_POINTLIGHTS (src/platform/linux/plat.cpp), the AROS one calls
// GetVar(key, v, n, 0) (src/platform/aros/plat.cpp), so the same three names
// work on both. An absent or empty variable keeps the default silently; a
// value settings_parse refuses keeps the default and logs one settings_bad
// line, so a typo is visible once and never fatal.
//
// settings_set is the same path backwards: parse the value, keep the cached
// struct in step, then write the canonical spelling through pl_env_set
// (setenv on Linux; SetVar with GVF_GLOBAL_ONLY|GVF_SAVE_VAR on AROS, which
// writes ENV: and ENVARC:). Only valid settings reach the variable, so the
// variable always holds a spelling settings_load will accept.
#include <cstring>
#include "platform.h"
#include "rt_fmt.h"
#include "settings.h"

// The keys settings_parse accepts, in the order they are read. Spelled
// out here as well because settings.cpp's own table is private to it: this is
// the reader, that is the parser.
static const char* const k_keys[SET_COUNT] = { "Kitty/Fog", "Kitty/PointLights", "Kitty/Resolution",
                                               "Kitty/Display" };

void settings_load(Settings& s, Plat& p) {
    s = settings_default();
    for (u32 i = 0; i < (u32)SET_COUNT; i++) {
        char v[64];
        pl_env_get(p, k_keys[i], v, sizeof v);
        if (!v[0]) continue;                      // missing key: the default, silently (§4.15 E)
        if (settings_parse(&s, k_keys[i], v)) continue;
        char line[160];
        rt_fmt(line, sizeof line, "settings_bad key=%s value=%s", k_keys[i], v);
        pl_log(p, line);                          // §4.15 E: log once, keep the default
    }
}

void settings_set(Settings& s, Plat& p, const char* key, const char* value) {
    Settings tmp = s;
    u8 field = 0;
    char line[192];
    const char* k = key ? key : "";
    const char* v = value ? value : "";
    if (!key || !value || !settings_field(key, &field) || !settings_parse(&tmp, key, value)) {
        rt_fmt(line, sizeof line, "settings_bad key=%s value=%s", k, v);
        pl_log(p, line);                          // same refusal line as the loader
        return;
    }
    s = tmp;
    const char* canon = settings_value(s, field);
    if (pl_env_set(p, k, canon)) {
        rt_fmt(line, sizeof line, "settings_set key=%s value=%s", k, canon);
    } else {
        rt_fmt(line, sizeof line, "env_write_failed key=%s", k);
    }
    pl_log(p, line);
}

// M4h D261: the key table's variable, read and written like the settings.
void keys_default(KeySet& k) {
    for (u8 i = 0; i < KEY_COUNT; i++) k.raw[i] = pl_key_code(keys_plk(i));
}

void keys_load(KeySet& k, Plat& p) {
    keys_default(k);
    char v[64];
    pl_env_get(p, "Kitty/Keys", v, sizeof v);
    if (!v[0] || keys_parse(&k, v, pl_key_code(PLK_ESC))) return;
    char line[128];
    rt_fmt(line, sizeof line, "settings_bad key=Kitty/Keys value=%s", v);
    pl_log(p, line);
}

void keys_save(const KeySet& k, Plat& p) {
    char v[KEYS_TEXT], line[96];
    keys_format(k, v);
    if (pl_env_set(p, "Kitty/Keys", v)) rt_fmt(line, sizeof line, "settings_set key=Kitty/Keys value=%s", v);
    else rt_fmt(line, sizeof line, "env_write_failed key=Kitty/Keys");
    pl_log(p, line);
}
