// story.cpp — D308, D309, D311: see story.h.
#include "story.h"
#include "font.h"
#include <cstring>

// GDD v3 3.2
const StoryCore STORY_CORE[STORY_CORES] = {
    { "The 68k Core", "Exec" }, { "The PPC Core", "Intuition" }, { "The x86 Core", "Graphics" },
    { "The ARM Core", "DOS" }, { "The SMP Heart", "Layers" },
};

static constexpr u8 PAL_PANEL = 0, PAL_GOAL = 7, PAL_TEXT = 13, PAL_WAIT = 14;   // menu.cpp's, and the patrols' red
static const char* const k_part[PART_COUNT] = { "opening", "core1", "core2", "core3", "core4", "core5",
                                                "free1", "free2", "free3", "free4", "fred", "disk1" };
static const char* const k_picture[PIC_COUNT] = { "none", "modules", "frozen", "core", "free", "kathy", "fred", "note" };

static bool ring(u32 picture) { return picture >= PIC_MODULES && picture <= PIC_FREE; }

static bool person(u32 picture) { return picture == PIC_KATHY || picture == PIC_FRED; }

static u32 len_of(const char* s) { return (u32)std::strlen(s); }

// The word at p, up to a blank or the end; its place in the names, or n.
static u32 word_in(const char*& p, const char* end, const char* const* names, u32 n) {
    while (p < end && *p == ' ') p++;
    const char* w = p;
    while (p < end && *p != ' ') p++;
    for (u32 i = 0; i < n; i++) {
        if (len_of(names[i]) == (u32)(p - w) && std::memcmp(names[i], w, (size_t)(p - w)) == 0) return i;
    }
    return n;
}

static bool line_ok(const StoryPage& p, const char* s, u32 n) {
    if (n > (person(p.picture) ? 19u : p.picture == PIC_NOTE ? 34u : 38u)) return false;
    for (u32 i = 0; i < n; i++) if (s[i] < 0x20 || s[i] > 0x7E) return false;
    return true;
}

static bool parse_line(Story& s, const char* p, const char* end) {
    auto key = [&](const char* k) {
        u32 n = len_of(k);
        if ((u32)(end - p) < n || std::memcmp(p, k, n) != 0 || (p + n < end && p[n] != ' ')) return false;
        p += n;
        if (p < end) p++;                              // one blank
        return true;
    };
    if (p == end || *p == ';') return true;
    if (key("PAGE")) {
        if (s.count == STORY_PAGES || (s.count && !s.page[s.count - 1].title[0])) return false;
        StoryPage& g = s.page[s.count];
        std::memset(&g, 0, sizeof g);
        g.part = (u8)word_in(p, end, k_part, PART_COUNT);
        g.picture = (u8)word_in(p, end, k_picture, PIC_COUNT);
        while (p < end && *p == ' ') p++;
        bool whose = g.part >= PART_CORE && g.part < PART_FRED;   // core and free need a Core
        if (g.part == PART_COUNT || g.picture == PIC_COUNT || p != end ||
            (!whose && (g.picture == PIC_CORE || g.picture == PIC_FREE))) return false;
        s.count++;
        return true;
    }
    if (!s.count) return false;
    StoryPage& g = s.page[s.count - 1];
    if (key("TITLE")) {
        u32 n = (u32)(end - p);
        if (g.title[0] || n == 0 || !line_ok(g, p, n)) return false;
        std::memcpy(g.title, p, n);
        return true;
    }
    if (key("TEXT")) {
        u32 n = (u32)(end - p);
        if (g.lines == (ring(g.picture) ? 5u : STORY_LINES) || !line_ok(g, p, n)) return false;
        std::memcpy(g.text[g.lines++], p, n);
        return true;
    }
    return false;
}

u32 story_parse(Story& s, const char* data, size_t n) {
    s.count = 0;
    u32 line = 0;
    const char* p = data;
    const char* end = data + n;
    while (p < end) {
        const char* e = p;
        while (e < end && *e != '\n') e++;
        line++;
        if (!parse_line(s, p, e)) { s.count = 0; return line; }
        p = e < end ? e + 1 : e;
    }
    bool all = s.count && s.page[s.count - 1].title[0];
    for (u32 i = 0; i < PART_COUNT; i++) all = all && story_count(s, i) > 0;
    if (all) return 0;
    s.count = 0;
    return line + 1;
}

u32 story_count(const Story& s, u32 part) {
    u32 n = 0;
    for (u32 i = 0; i < s.count; i++) n += s.page[i].part == part ? 1u : 0u;
    return n;
}

const StoryPage* story_page(const Story& s, u32 part, u32 n) {
    for (u32 i = 0; i < s.count; i++) if (s.page[i].part == part && n-- == 0) return &s.page[i];
    return 0;
}

// The ring: module c waits for module c + 1. A module that is free holds nothing and waits for nobody.
static void ring_rects(UiFrame* f, const float (*at)[2], u32 freed, u32 goal) {
    auto rect = [f](float x0, float y0, float x1, float y1, u8 pal) { frame_rect(f, x0, y0, x1, y1, pal); };
    auto waits = [freed](u32 c) { return !((freed >> c | freed >> ((c + 1u) % STORY_CORES)) & 1u); };
    constexpr float W = 42.0f, H = 9.0f;
    constexpr u8 L = PAL_WAIT;
    if (waits(0)) { rect(202, 47, 255, 49, L); rect(253, 49, 255, 72, L); rect(250, 69, 258, 72, L); rect(252, 72, 256, 75, L); }
    if (waits(1)) { rect(239, 95, 241, 120, L); rect(236, 117, 244, 120, L); rect(238, 120, 242, 123, L); }
    if (waits(2)) { rect(142, 133, 184, 135, L); rect(142, 130, 145, 138, L); rect(139, 132, 142, 136, L); }
    if (waits(3)) { rect(79, 100, 81, 125, L); rect(76, 100, 84, 103, L); rect(78, 97, 82, 100, L); }
    if (waits(4)) { rect(65, 47, 67, 77, L); rect(67, 47, 113, 49, L); rect(110, 44, 113, 52, L); rect(113, 46, 116, 50, L); }
    for (u32 c = 0; c < STORY_CORES; c++) {
        float x = at[c][0], y = at[c][1];
        bool full = c == goal || (freed >> c & 1u);
        rect(x - W, y - H, x + W, y + H, c == goal ? PAL_GOAL : full ? PAL_TEXT : L);
        if (!full) rect(x - W + 2.0f, y - H + 2.0f, x + W - 2.0f, y + H - 2.0f, PAL_PANEL);
    }
}

// The text with {rooms} filled in.
static void fill(char* out, const char* s, u32 rooms) {
    const char* at = std::strstr(s, "{rooms}");
    if (!at) { std::memcpy(out, s, len_of(s) + 1u); return; }
    u32 n = (u32)(at - s);
    std::memcpy(out, s, n);
    if (rooms > 99u) rooms = 99u;
    if (rooms > 9u) out[n++] = (char)('0' + rooms / 10u);
    out[n++] = (char)('0' + rooms % 10u);
    std::memcpy(out + n, at + 7, len_of(at + 7) + 1u);
}

u32 story_frame(const StoryPage& p, u32 n, u32 count, u32 rooms, UiQuad* out, u32 cap, u32* nrect) {
    static UiFrame f = {};                                  // off the AROS stack
    static const float at[STORY_CORES][2] = { { 160, 48 }, { 254, 86 }, { 226, 134 }, { 94, 134 }, { 66, 86 } };
    u32 total = 0;
    bool fits = true;
    auto flush = [&]() {
        if (total + f.nquad > cap) fits = false;
        else { std::memcpy(out + total, f.quads, f.nquad * sizeof(UiQuad)); total += f.nquad; }
        f.nrect = f.nquad = 0;
    };
    f.nrect = f.nquad = 0;
    bool with = ring(p.picture), kathy = person(p.picture);
    u32 core = p.part >= PART_FRED ? 0u : p.part >= PART_FREE ? p.part - (u32)PART_FREE : p.part ? p.part - 1u : 0u;
    u32 freed = p.picture == PIC_MODULES ? 31u : p.picture == PIC_FROZEN ? 0u : (1u << core) - 1u;
    if (p.picture == PIC_FREE) freed |= 1u << core;
    u32 goal = p.picture == PIC_CORE ? core : STORY_CORES;

    char go[24];
    std::memcpy(go, "Fire: go on  0/0", 17);
    go[13] = (char)('1' + n % 9u);
    go[15] = (char)('0' + count % 10u);
    float mid = kathy ? 92.0f : 160.0f;
    if (kathy) { frame_rect(&f, 8, 32, 176, 236, PAL_WAIT); frame_rect(&f, 10, 34, 174, 234, PAL_PANEL); }
    else frame_rect(&f, 0, 0, (float)UI_W, (float)UI_H, PAL_PANEL);
    bool note = p.picture == PIC_NOTE;                 // a sheet of paper
    if (note) frame_rect(&f, 16, 62, 304, 226, PAL_TEXT);
    if (with) ring_rects(&f, at, freed, goal);
    *nrect = f.nrect;
    flush();

    auto line = [&](float x, float y, const char* s, u8 pal) {
        page_text(&f, x - (float)(len_of(s) * FONT_GLYPH_W) / 2.0f, y, s, pal);
        flush();
    };
    if (with) {
        for (u32 c = 0; c < STORY_CORES; c++) {
            line(at[c][0], at[c][1] - 4.0f, STORY_CORE[c].module, c == goal || (freed >> c & 1u) ? PAL_PANEL : PAL_TEXT);
        }
    }
    line(mid, with ? 16.0f : kathy ? 44.0f : 40.0f, p.title, PAL_GOAL);
    for (u32 i = 0; i < p.lines; i++) {
        char t[STORY_TEXT + 4];
        fill(t, p.text[i], rooms);
        line(note ? 24.0f + (float)(len_of(t) * FONT_GLYPH_W) / 2.0f : mid, (with ? 160.0f : kathy ? 66.0f : 76.0f) + (float)i * (with ? 15.0f : 16.0f), t, note ? PAL_PANEL : PAL_TEXT);
    }
    line(mid, kathy ? 220.0f : 244.0f, go, PAL_GOAL);
    return fits ? total : 0u;
}
