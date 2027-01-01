// story.cpp — D308, D309, D311, D340: see story.h.
#include "story_later.h"
#include "font.h"
#include <cstring>

// GDD v3 3.2
const StoryCore STORY_CORE[STORY_CORES] = {
    { "RAM: and the CPU", "Exec" }, { "The Screens", "Intuition" }, { "The Beam", "Graphics" },
    { "Behind the Windows", "Layers" }, { "The Drawers", "DOS" },
};

static constexpr u8 BLUE = 8, ORANGE = 7, WHITE = 13;     // r_page_colours makes them Workbench 1.x's
static const char* const k_part[PART_COUNT] = { "opening", "core1", "core2", "core3", "core4", "core5",
                                                "free1", "free2", "free3", "free4", "fred", "disk1", "disk2", "disk3", "boss1", "boss2", "readme", "push", "moves" };
// D340: the file a part is, in the window's title. A note has its Core's disk.
static const char* const k_file[PART_COUNT] = { "SYS:README.1st", "CPU:README", "Screens:README", "Beam:README", "Windows:README", "Drawers:README",
                                                "CPU:README.2nd", "Screens:README.2nd", "Beam:README.2nd", "Windows:README.2nd",
                                                "Disks:README", "FF1121:README", "FF1122:README", "FF1123:README", "CPU:LevelSeven.doc", "Screens:Pointer.doc", "PD:NoDeadlock.readme", "Screens:Mouse.doc", "Screens:Mouse.doc" };
static const char* const k_note[STORY_CORES] = { "CPU:note.txt", "Screens:note.txt", "Beam:note.txt", "Windows:note.txt", "Drawers:note.txt" };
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

static void rect(UiFrame* f, float x0, float y0, float x1, float y1, u8 pal) { frame_rect(f, x0, y0, x1, y1, pal); }

// D340: a window of Workbench 1.x: a white border, and a title bar with stripes, the close gadget and the two depth ones.
static void window(UiFrame* f, float x0, float y0, float x1, float y1, u32 title) {
    rect(f, x0, y0, x1, y1, WHITE);
    rect(f, x0 + 2.0f, y0 + 11.0f, x1 - 2.0f, y1 - 2.0f, BLUE);
    rect(f, x0 + 2.0f, y0 + 1.0f, x0 + 12.0f, y0 + 10.0f, BLUE);
    rect(f, x0 + 4.0f, y0 + 2.0f, x0 + 10.0f, y0 + 9.0f, WHITE);
    rect(f, x0 + 6.0f, y0 + 4.0f, x0 + 8.0f, y0 + 7.0f, ORANGE);
    float t = x0 + 18.0f + (float)(title * FONT_GLYPH_W);
    for (u32 i = 0; i < 2u; i++) rect(f, t, y0 + 3.0f + 3.0f * (float)i, x1 - 28.0f, y0 + 5.0f + 3.0f * (float)i, BLUE);
    for (u32 i = 0; i < 2u; i++) {
        float x = x1 - 25.0f + 12.0f * (float)i;
        rect(f, x, y0 + 1.0f, x + 11.0f, y0 + 10.0f, BLUE);
        rect(f, x + 1.0f, y0 + 2.0f, x + 7.0f, y0 + 7.0f, i ? ORANGE : WHITE);
        rect(f, x + 4.0f, y0 + 4.0f, x + 10.0f, y0 + 9.0f, i ? WHITE : ORANGE);
    }
}

// The ring in letters: module c waits for module c + 1. A module that is free holds nothing and waits for nobody.
struct RingText { u8 col, row; const char* s; };
static const RingText k_wait[STORY_CORES][3] = {
    { { 25, 1, "------+" }, { 31, 2, "|" }, { 31, 3, "v" } },
    { { 31, 7, "|" }, { 31, 8, "v" }, { 0, 0, "" } },
    { { 13, 10, "<-----------" }, { 0, 0, "" }, { 0, 0, "" } },
    { { 6, 7, "^" }, { 6, 8, "|" }, { 0, 0, "" } },
    { { 6, 1, "+---->" }, { 6, 2, "|" }, { 6, 3, "|" } },
};
static const u8 k_box[STORY_CORES][2] = { { 12, 0 }, { 25, 4 }, { 25, 9 }, { 0, 9 }, { 0, 4 } };
constexpr float RING_X = 8.0f, RING_Y = 36.0f;

// The text with {rooms} filled in.
void story_fill(char* out, const char* s, u32 rooms) {
    const char* at = std::strstr(s, "{rooms}");
    if (!at) { std::memcpy(out, s, len_of(s) + 1u); return; }
    u32 n = (u32)(at - s);
    std::memcpy(out, s, n);
    if (rooms > 99u) rooms = 99u;
    if (rooms > 9u) out[n++] = (char)('0' + rooms / 10u);
    out[n++] = (char)('0' + rooms % 10u);
    std::memcpy(out + n, at + 7, len_of(at + 7) + 1u);
}

static u32 page_1985(const StoryPage& p, u32 n, u32 count, u32 rooms, UiQuad* out, u32 cap, u32* nrect) {
    static UiFrame f = {};                                  // off the AROS stack
    u32 total = 0;
    bool fits = true;
    auto flush = [&]() {
        if (total + f.nquad > cap) fits = false;
        else { std::memcpy(out + total, f.quads, f.nquad * sizeof(UiQuad)); total += f.nquad; }
        f.nrect = f.nquad = 0;
    };
    f.nrect = f.nquad = 0;
    bool with = ring(p.picture), side = person(p.picture), note = p.picture == PIC_NOTE;
    u32 core = p.part >= PART_FRED ? 0u : p.part >= PART_FREE ? p.part - (u32)PART_FREE : p.part ? p.part - 1u : 0u;
    u32 freed = p.picture == PIC_MODULES ? 31u : p.picture == PIC_FROZEN ? 0u : (1u << core) - 1u;
    if (p.picture == PIC_FREE) freed |= 1u << core;
    u32 goal = p.picture == PIC_CORE ? core : STORY_CORES;
    auto lit = [&](u32 c) { return c == goal || (freed >> c & 1u); };

    // The pager's last line: how much of the file has been read.
    char more[24];
    u32 pct = count ? (n + 1u) * 100u / count : 100u, m = pct < 100u ? 9u : 8u;
    std::memcpy(more, pct < 100u ? "-- More (" : "-- End (", pct < 100u ? 9 : 8);
    if (pct >= 100u) { more[m++] = '1'; pct = 0; }
    more[m++] = (char)('0' + pct / 10u);
    more[m++] = (char)('0' + pct % 10u);
    std::memcpy(more + m, "%) --", 6);

    const char* file = note ? k_note[core] : k_file[p.part];
    float x0 = side ? 8.0f : 0.0f, y0 = side ? 32.0f : 0.0f, x1 = side ? 176.0f : (float)UI_W, y1 = side ? 236.0f : (float)UI_H;
    float x = x0 + 8.0f, end = side ? 208.0f : 241.0f;
    float last = x + (float)(len_of(more) * FONT_GLYPH_W);
    window(&f, x0, y0, x1, y1, len_of(file));
    rect(&f, x - 2.0f, end - 2.0f, last + 2.0f, end + 9.0f, WHITE);
    rect(&f, last + 4.0f, end - 2.0f, last + 12.0f, end + 9.0f, ORANGE);       // the cursor
    if (with) {
        for (u32 c = 0; c < STORY_CORES; c++) {
            float bx = RING_X + 8.0f * (float)k_box[c][0], by = RING_Y + 8.0f * (float)k_box[c][1];
            if (lit(c)) rect(&f, bx + 8.0f, by + 7.0f, bx + 96.0f, by + 17.0f, c == goal ? ORANGE : WHITE);
        }
    }
    *nrect = f.nrect;
    flush();

    auto line = [&](float lx, float ly, const char* s, u8 pal) {
        page_text(&f, lx, ly, s, pal);
        flush();
    };
    auto row = [&](float lx, float ly, char edge, char fill_with, u32 w) {      // one row of a frame
        char t[STORY_TEXT];
        for (u32 i = 0; i < w; i++) t[i] = i == 0 || i + 1u == w ? edge : fill_with;
        t[w] = 0;
        line(lx, ly, t, WHITE);
    };
    line(x0 + 15.0f, y0 + 2.0f, file, BLUE);
    u32 tl = len_of(p.title);
    float ty = y0 + 20.0f, text = 0.0f, step = 17.0f;
    if (with || side || note) {                             // a title with a line under it
        ty = y0 + 16.0f;
        line(x, ty, p.title, ORANGE);
        row(x, ty + 8.0f, '=', '=', tl);
        text = with ? 142.0f : side ? 66.0f : 62.0f;
        if (side) step = 15.0f;
    } else {                                                // or a banner of stars
        row(x, ty, '*', '*', 38);
        row(x, ty + 8.0f, '*', ' ', 38);
        row(x, ty + 16.0f, '*', '*', 38);
        line(x + 8.0f * (float)((38u - tl) / 2u), ty + 8.0f, p.title, ORANGE);
        text = 60.0f;
    }
    if (note) {                                             // a sheet of letters
        u32 rows = 2u * p.lines + 1u;
        row(x, text - 16.0f, '.', '-', 38);
        for (u32 i = 0; i < rows; i++) row(x, text - 8.0f + 8.0f * (float)i, '|', ' ', 38);
        row(x, text - 8.0f + 8.0f * (float)rows, '\'', '-', 38);
        x += 16.0f;
        step = 16.0f;
    }
    if (with) {
        for (u32 c = 0; c < STORY_CORES; c++) {
            float bx = RING_X + 8.0f * (float)k_box[c][0], by = RING_Y + 8.0f * (float)k_box[c][1];
            row(bx, by, '+', '-', 13);
            row(bx, by + 8.0f, '|', ' ', 13);
            row(bx, by + 16.0f, '+', '-', 13);
            const char* s = STORY_CORE[c].module;
            line(bx + 8.0f * (float)((13u - len_of(s)) / 2u), by + 8.0f, s, lit(c) ? BLUE : WHITE);
            if ((freed >> c | freed >> ((c + 1u) % STORY_CORES)) & 1u) continue;
            for (const RingText& w : k_wait[c]) line(RING_X + 8.0f * (float)w.col, RING_Y + 8.0f * (float)w.row, w.s, ORANGE);
        }
    }
    for (u32 i = 0; i < p.lines; i++) {
        char t[STORY_TEXT + 4];
        story_fill(t, p.text[i], rooms);
        line(x, text + (float)i * step, t, WHITE);
    }
    line(x0 + 8.0f, end, more, BLUE);
    if (side) line(x0 + 8.0f, end + 13.0f, "Fire: go on", ORANGE);
    else line((float)UI_W - 96.0f, end, "Fire: go on", ORANGE);
    return fits ? total : 0u;
}

u32 story_era(u32 part, u32 look) {
    if (part == PART_OPENING || part == PART_BOSS1) return 1;
    if (part == PART_PUSH || part == PART_MOVES || part == PART_BOSS2) return 2;   // D355: The Screens
    if (part == PART_README) return STORY_ERAS;                       // she reads it at the end
    if (part >= PART_CORE && part < PART_FREE) return part - PART_CORE + 1u;
    if (part >= PART_FREE && part < PART_FRED) return part - PART_FREE + 1u;
    return look < 1u ? 1u : look > STORY_ERAS ? STORY_ERAS : look;
}

u32 story_frame(const StoryPage& p, u32 era, u32 n, u32 count, u32 rooms, UiQuad* out, u32 cap, u32* nrect) {
    return era < 2u ? page_1985(p, n, count, rooms, out, cap, nrect) : story_later(p, era, n, count, rooms, out, cap, nrect);
}
