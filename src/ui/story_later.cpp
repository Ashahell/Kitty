// story_later.cpp — D341: the story's pages from the second Core on. Chapter 2 has a help window of Workbench 2,
// chapter 3 a web page of the 1990s, chapter 4 a sheet in a document viewer, chapter 5 a dark page of today.
#include "story_later.h"
#include "font.h"
#include "type.h"
#include <cstring>

// A page's colours: what an entry is for is the same in every time, as far as the time has it.
enum Ink : u8 { BACK = 0, PAPER, TEXT_INK, HEAD, ACCENT, LIGHT, SHADE, BAR, BAR_INK, SOFT, DIM, GOAL, GOAL_INK, FREE_BOX, SHEET, EDGE };
const u8 STORY_COLOUR[STORY_ERAS][16][3] = {
    { {0,0,0}, {0,0,0}, {0,0,0}, {0,0,0}, {0,0,0}, {0,0,0}, {0,0,0}, {255,136,0}, {0,85,170}, {0,0,0}, {0,0,0}, {0,0,0}, {0,0,0}, {255,255,255}, {0,0,0}, {0,0,0} },
    { {170,170,170}, {170,170,170}, {0,0,0}, {0,0,0}, {102,136,187}, {255,255,255}, {0,0,0}, {102,136,187}, {0,0,0}, {170,170,170}, {85,85,85}, {102,136,187}, {255,255,255}, {255,255,255}, {255,255,255}, {0,0,0} },
    { {192,192,192}, {255,255,255}, {0,0,0}, {128,0,0}, {0,0,238}, {255,255,255}, {112,112,112}, {0,0,128}, {255,255,255}, {223,223,223}, {112,112,112}, {255,204,0}, {0,0,0}, {153,221,153}, {255,255,204}, {0,0,0} },
    { {88,98,112}, {255,255,255}, {51,51,51}, {28,78,138}, {52,120,200}, {248,250,252}, {150,160,172}, {222,229,238}, {50,60,75}, {205,212,222}, {140,148,158}, {52,120,200}, {255,255,255}, {216,232,205}, {255,248,214}, {190,198,208} },
    { {13,17,23}, {13,17,23}, {214,222,232}, {255,255,255}, {88,166,255}, {48,54,61}, {33,38,45}, {22,27,34}, {139,148,158}, {33,38,45}, {110,118,129}, {31,111,235}, {255,255,255}, {35,134,54}, {22,27,34}, {48,54,61} },
};

static const char* const k_disk[STORY_CORES] = { "CPU", "Screens", "Beam", "Windows", "Drawers" };

namespace {
// Rects first, then what is drawn with the font's texture: a rect after a letter is a mistake, and ok goes off.
struct Pen {
    UiQuad* out;
    u32 cap, n, nrect;
    bool ok;

    UiQuad* add(float x0, float y0, float x1, float y1, u8 pal) {
        if (n == cap || x1 <= x0 || y1 <= y0) { ok = false; return 0; }
        UiQuad& q = out[n++];
        std::memset(&q, 0, sizeof q);
        q.x0 = x0; q.y0 = y0; q.x1 = x1; q.y1 = y1;
        q.pal = pal;
        return &q;
    }
    void rect(float x0, float y0, float x1, float y1, u8 pal, u32 top = 0, u32 bottom = 0) {
        if (nrect != n) ok = false;
        if (UiQuad* q = add(x0, y0, x1, y1, pal)) { q->pad[0] = (u8)top; q->pad[1] = (u8)bottom; nrect++; }
    }
    // Raised, or pressed in: one line of light and one of shade.
    void bevel(float x0, float y0, float x1, float y1, u8 pal, bool in = false, float w = 0.5f, float h = 1.0f) {
        rect(x0, y0, x1, y1, in ? SHADE : LIGHT);
        rect(x0 + w, y0 + h, x1, y1, in ? LIGHT : SHADE);
        rect(x0 + w, y0 + h, x1 - w, y1 - h, pal);
    }
    void old_text(float x, float y, const char* s, u8 pal) {              // the 8x8 letters
        for (; *s; s++, x += 8.0f) {
            if (*s == ' ') continue;
            UiQuad* q = add(x, y, x + 8.0f, y + 8.0f, pal);
            if (!q) return;
            u32 tx = 0, ty = 0;
            font_cell((u8)*s, &tx, &ty);
            q->u0 = (float)tx / (float)FONT_ATLAS_W; q->u1 = (float)(tx + 8u) / (float)FONT_ATLAS_W;
            q->v0 = (float)ty / (float)FONT_ATLAS_H; q->v1 = (float)(ty + 8u) / (float)FONT_ATLAS_H;
        }
    }
    // type.h's letters: y is the baseline, and a capital is size high.
    float text(float x, float y, const char* s, u8 pal, float size, u8 style) {
        float unit = size / 14.0f, texel = unit / TYPE_SCALE;
        const bool heavy = style == TYPE_BOLD || style == TYPE_HARD_BOLD;
        for (; *s; s++) {
            float w = type_advance(*s) + (heavy ? TYPE_BOLD_MORE : 0.0f);
            if (*s != ' ') {
                float tw = TYPE_X + type_advance(*s) * TYPE_SCALE + 2.0f;
                if (tw > (float)TYPE_CELL_W) tw = (float)TYPE_CELL_W;
                const float up = *s == '.' ? TYPE_Y - 8.0f : 1.0f;     // a dot may be drawn large
                UiQuad* q = add(x - (TYPE_X - 1.0f) * texel, y - (TYPE_Y - up) * texel, x + (tw - TYPE_X) * texel, y + 11.0f * texel, pal);
                if (!q) return x;
                u32 i = (u32)(u8)*s - FONT_FIRST;
                float cx = (float)(i % TYPE_COLS * TYPE_CELL_W), cy = (float)(TYPE_TOP + i / TYPE_COLS * TYPE_CELL_H);
                q->u0 = (float)style + (cx + 1.0f) / (float)TYPE_TEX_W; q->u1 = (float)style + (cx + tw) / (float)TYPE_TEX_W;
                q->v0 = (cy + up) / (float)TYPE_TEX_H; q->v1 = (cy + TYPE_Y + 11.0f) / (float)TYPE_TEX_H;
            }
            x += w * unit;
        }
        return x;
    }
    // Round the corners of a rect that is there, in the colour of what is behind it.
    void round(float x0, float y0, float x1, float y1, float r, u8 behind, u32 dark = 0) {
        const float u = (float)(TYPE_CORNER % TYPE_COLS * TYPE_CELL_W) + TYPE_CORNER_AT, v = (float)(TYPE_TOP + TYPE_CORNER / TYPE_COLS * TYPE_CELL_H) + TYPE_CORNER_AT;
        for (u32 i = 0; i < 4u; i++) {
            bool right = i & 1u, low = i & 2u;
            float x = right ? x1 - r : x0, y = low ? y1 - r : y0;
            UiQuad* q = add(x, y, x + r, y + r, behind);
            if (!q) return;
            q->pad[0] = q->pad[1] = (u8)dark;
            float ua = 1.0f + u / (float)TYPE_TEX_W, ub = 1.0f + (u + TYPE_CORNER_R) / (float)TYPE_TEX_W;
            float va = v / (float)TYPE_TEX_H, vb = (v + TYPE_CORNER_R) / (float)TYPE_TEX_H;
            q->u0 = right ? ub : ua; q->u1 = right ? ua : ub;
            q->v0 = low ? vb : va; q->v1 = low ? va : vb;
        }
    }
    void arrow(float x, float y, u32 dir, u8 pal) {                       // its point: 0 right, 1 down, 2 left, 3 up
        for (u32 i = 0; i < 5u; i++) {
            float a = (float)i, b = a + 1.0f, w = 0.5f + 0.75f * a;
            if (dir == 0) rect(x - b, y - w, x - a, y + w, pal);
            else if (dir == 2) rect(x + a, y - w, x + b, y + w, pal);
            else if (dir == 1) rect(x - w, y - b, x + w, y - a, pal);
            else rect(x - w, y + a, x + w, y + b, pal);
        }
    }
};
}

static float width(const char* s, float size, bool heavy = false) { return (type_width(s) + (heavy ? TYPE_BOLD_MORE * (float)std::strlen(s) : 0.0f)) * size / 14.0f; }

static void put(char* t, u32& n, const char* s) { while (*s) t[n++] = *s++; t[n] = 0; }
static void put(char* t, u32& n, u32 v) { if (v > 9u) t[n++] = (char)('0' + v / 10u % 10u); t[n++] = (char)('0' + v % 10u); t[n] = 0; }

// The ring: component c waits for c + 1. Three columns between x0 and x1; the top is its own.
static constexpr float BOX_H = 18.0f;
struct Ring {
    u32 goal, freed;
    float x0, x1, w, top;            // w: a box
    bool lit(u32 c) const { return c == goal || (freed >> c & 1u); }
    void place(float a, float b, float wide, float y) { x0 = a; x1 = b; w = wide; top = y; }
    float x(u32 c) const { return c == 0 ? (x0 + x1 - w) * 0.5f : c < 3u ? x1 - w : x0; }
    float y(u32 c) const { return top + (c == 0 ? 0.0f : c == 1u || c == 4u ? 28.0f : 60.0f); }
};

static void ring_lines(Pen& k, const Ring& g, float t) {
    const float mid = BOX_H * 0.5f, right = g.x1 - g.w * 0.5f, left = g.x0 + g.w * 0.5f, top = g.top;
    for (u32 c = 0; c < STORY_CORES; c++) {
        if ((g.freed >> c | g.freed >> ((c + 1u) % STORY_CORES)) & 1u) continue;
        if (c == 0) {
            k.rect(g.x(0) + g.w, top + mid - t, right + t, top + mid + t, ACCENT);
            k.rect(right - t, top + mid, right + t, top + 24.0f, ACCENT);
            k.arrow(right, top + 27.0f, 1, ACCENT);
        } else if (c == 1) {
            k.rect(right - t, top + 28.0f + BOX_H, right + t, top + 56.0f, ACCENT);
            k.arrow(right, top + 59.0f, 1, ACCENT);
        } else if (c == 2) {
            k.rect(g.x0 + g.w + 4.0f, top + 60.0f + mid - t, g.x(2), top + 60.0f + mid + t, ACCENT);
            k.arrow(g.x0 + g.w + 1.0f, top + 60.0f + mid, 2, ACCENT);
        } else if (c == 3) {
            k.rect(left - t, top + 28.0f + BOX_H + 4.0f, left + t, top + 60.0f, ACCENT);
            k.arrow(left, top + 28.0f + BOX_H + 1.0f, 3, ACCENT);
        } else {
            k.rect(left - t, top + mid - t, left + t, top + 28.0f, ACCENT);
            k.rect(left, top + mid - t, g.x(0) - 4.0f, top + mid + t, ACCENT);
            k.arrow(g.x(0) - 1.0f, top + mid, 0, ACCENT);
        }
    }
}

// What a page needs in every time.
struct Page {
    const StoryPage& p;
    u32 n, count, rooms, core;
    bool with, side, note;
    Ring ring;
    char place[24];                 // "2 of 6", or "2 / 6"
};

static void lines(Pen& k, const Page& g, float x, float y, float step, float size, u8 style) {
    for (u32 i = 0; i < g.p.lines; i++) {
        char t[STORY_TEXT + 4];
        story_fill(t, g.p.text[i], g.rooms);
        if (!style) k.old_text(x, y + step * (float)i, t, TEXT_INK);
        else if (g.p.part == PART_README && std::strlen(t) > 10u && t[9] == ' ' && std::memchr(t, ':', 9)) {   // Short:    No deadlock
            k.text(x + 60.0f, y + step * (float)i, t + 10, TEXT_INK, size, style);
            t[9] = 0;
            k.text(x, y + step * (float)i, t, DIM, size, style);
        } else if (t[0] == '*' && t[1] == ' ') {                            // a list: a dot, and the text beside it
            k.text(x + 2.0f, y + step * (float)i - size * 0.2f, ".", ACCENT, size * 2.0f, style > 2 ? TYPE_HARD : TYPE_BOLD);
            k.text(x + 10.0f, y + step * (float)i, t + 2, TEXT_INK, size, style);
        } else k.text(x, y + step * (float)i, t, TEXT_INK, size, style);
    }
}

// 1991: grey, with light from the upper left, and buttons under the title.
static void page_1991(Pen& k, Page& g) {
    float x0 = g.side ? 8.0f : 0.0f, y0 = g.side ? 24.0f : 0.0f, x1 = g.side ? 178.0f : 320.0f, y1 = g.side ? 240.0f : 256.0f;
    k.bevel(x0, y0, x1, y1, BACK);
    k.bevel(x0 + 0.5f, y0 + 1.0f, x1 - 0.5f, y0 + 12.0f, BAR);
    k.bevel(x0 + 0.5f, y0 + 1.0f, x0 + 11.0f, y0 + 12.0f, BAR);           // close
    k.rect(x0 + 4.5f, y0 + 4.0f, x0 + 7.0f, y0 + 9.0f, SHADE);
    k.rect(x0 + 5.0f, y0 + 5.0f, x0 + 6.5f, y0 + 8.0f, LIGHT);
    for (u32 i = 0; i < 2u; i++) {                                        // zoom and depth
        float x = x1 - 23.0f + 11.0f * (float)i;
        k.bevel(x, y0 + 1.0f, x + 11.5f, y0 + 12.0f, BAR);
        k.rect(x + 2.5f, y0 + 3.0f, x + 8.0f, y0 + 9.0f, SHADE);
        k.rect(x + 3.0f, y0 + 4.0f, x + 7.5f, y0 + 8.0f, i ? BACK : BAR);
        k.rect(x + (i ? 4.5f : 3.0f), y0 + (i ? 5.0f : 4.0f), x + (i ? 9.5f : 5.0f), y0 + (i ? 10.0f : 6.0f), SHADE);
        k.rect(x + (i ? 5.0f : 3.0f), y0 + (i ? 6.0f : 4.0f), x + (i ? 9.0f : 4.5f), y0 + (i ? 9.0f : 5.0f), LIGHT);
    }
    static const char* const button[4] = { "Contents", "Index", "Help", "Retrace" };
    u32 nb = g.side ? 2u : 4u;
    float bx = x0 + 6.0f, by = y0 + 15.0f, at[4] = {};
    for (u32 i = 0; i < nb; i++) {
        float w = 8.0f * (float)std::strlen(button[i]) + 9.0f;
        k.bevel(bx, by, bx + w, by + 13.0f, BACK);
        at[i] = bx + 4.5f;
        bx += w + 3.0f;
    }
    float bar = y1 - 22.0f, top = y0 + 32.0f;                             // the bar at the right shows how far
    k.bevel(x1 - 8.0f, top, x1 - 2.0f, bar, BACK, true);
    float part = (bar - top - 4.0f) / (float)g.count;
    k.bevel(x1 - 7.0f, top + 2.0f + part * (float)g.n, x1 - 3.0f, top + 2.0f + part * (float)(g.n + 1u), BAR);
    k.bevel(x1 - 104.0f, y1 - 18.0f, x1 - 5.0f, y1 - 4.0f, BACK);
    float x = x0 + 6.0f, tw = 8.0f * (float)std::strlen(g.p.title), ty = y0 + 36.0f;
    k.rect(x, ty + 10.0f, x + tw, ty + 11.0f, SHADE);
    float text = ty + 24.0f, step = g.side ? 14.0f : 17.0f;
    if (g.with) {
        g.ring.place(6.0f, 304.0f, 96.0f, 58.0f);
        ring_lines(k, g.ring, 1.0f);
        for (u32 c = 0; c < STORY_CORES; c++) {
            float bx0 = g.ring.x(c), by0 = g.ring.y(c);
            bool held = !g.ring.lit(c);
            k.bevel(bx0, by0, bx0 + g.ring.w, by0 + BOX_H, held ? BACK : c == g.ring.goal ? GOAL : FREE_BOX, held, 1.0f, 1.0f);
        }
        text = 150.0f;
    }
    if (g.note) {                                                         // a white sheet with a corner turned down
        float h = 17.0f * (float)g.p.lines + 14.0f;
        k.rect(x + 3.0f, text + 3.0f, x1 - 15.0f, text + h + 3.0f, DIM);
        k.rect(x, text, x1 - 18.0f, text + h, SHADE);
        k.rect(x + 0.5f, text + 1.0f, x1 - 18.5f, text + h - 1.0f, SHEET);
        for (u32 i = 0; i < 10u; i++) {
            float ex = x1 - 28.0f + (float)i, ey = text + (float)i;
            k.rect(ex, ey, x1 - 18.0f, ey + 1.0f, BACK);
            k.rect(x1 - 28.0f, ey, ex + 1.0f, ey + 1.0f, i < 9u ? DIM : SHADE);
            k.rect(ex, ey, ex + 1.0f, ey + 1.0f, SHADE);
        }
        x += 8.0f;
        text += 11.0f;
    }
    char t[40];
    u32 n = 0;
    put(t, n, k_disk[g.core]); put(t, n, g.note ? ":note.guide" : ":README.guide");
    if (g.p.part >= PART_FRED) { n = 0; put(t, n, g.p.part == PART_DISK1 ? "Boing!.guide" : g.p.part == PART_DISK2 ? "Digging.guide" : g.p.part == PART_DISK3 ? "Clicks.guide" : g.p.part == PART_BOSS2 ? "Pointer.guide" : g.p.part >= PART_PUSH ? "Mouse.guide" : "Disks.guide"); }
    k.old_text(x0 + 15.0f, y0 + 3.0f, t, BAR_INK);
    for (u32 i = 0; i < nb; i++) k.old_text(at[i], by + 3.0f, button[i], i % 3u ? DIM : TEXT_INK);
    k.old_text(x0 + 6.0f, ty, g.p.title, HEAD);
    k.old_text(x0 + 6.5f, ty, g.p.title, HEAD);                           // bold is once more, half a pixel on
    if (g.with) for (u32 c = 0; c < STORY_CORES; c++) {
        const char* s = STORY_CORE[c].module;
        k.old_text(g.ring.x(c) + (g.ring.w - 8.0f * (float)std::strlen(s)) * 0.5f, g.ring.y(c) + 5.0f, s,
                   c == g.ring.goal ? GOAL_INK : g.ring.lit(c) ? TEXT_INK : DIM);
    }
    lines(k, g, x, text, step, 0.0f, 0);
    if (!g.side) k.old_text(x0 + 6.0f, y1 - 15.0f, g.place, TEXT_INK);
    k.old_text(x1 - 98.0f, y1 - 15.0f, "Fire: go on", TEXT_INK);
}

// 1996: a browser. The letters have no smooth edges yet.
static void page_1996(Pen& k, Page& g) {
    float x0 = g.side ? 8.0f : 0.0f, y0 = g.side ? 24.0f : 0.0f, x1 = g.side ? 180.0f : 320.0f, y1 = g.side ? 240.0f : 256.0f;
    k.bevel(x0, y0, x1, y1, BACK, false, 1.0f, 1.0f);
    k.rect(x0 + 2.0f, y0 + 2.0f, x1 - 2.0f, y0 + 13.0f, BAR);
    k.bevel(x1 - 12.0f, y0 + 3.5f, x1 - 3.5f, y0 + 11.5f, BACK, false, 0.5f, 0.5f);
    static const char* const button[5] = { "Back", "Forward", "Home", "Reload", "Print" };
    u32 nb = g.side ? 3u : 5u;
    float at[5] = {}, bx = x0 + 3.0f, by = y0 + 15.0f;
    for (u32 i = 0; i < nb; i++) {
        float w = width(button[i], 7.0f) + 10.0f;
        k.bevel(bx, by, bx + w, by + 13.0f, BACK, false, 0.5f, 0.5f);
        at[i] = bx + 5.0f;
        bx += w + 2.0f;
    }
    k.bevel(x1 - 17.0f, by, x1 - 3.0f, by + 13.0f, BAR, true, 0.5f, 0.5f);
    float loc = by + 16.0f, field = x0 + 3.0f + (g.side ? 0.0f : 40.0f);
    k.bevel(field, loc, x1 - 3.0f, loc + 12.0f, PAPER, true, 0.5f, 0.5f);
    float top = loc + 15.0f, bottom = y1 - 14.0f;
    k.bevel(x0 + 2.0f, top, x1 - 2.0f, bottom, PAPER, true, 0.5f, 0.5f);
    k.bevel(x0 + 2.0f, bottom + 1.5f, x1 - 50.0f, y1 - 2.0f, BACK, true, 0.5f, 0.5f);
    k.bevel(x1 - 48.0f, bottom + 1.5f, x1 - 2.0f, y1 - 2.0f, BACK, true, 0.5f, 0.5f);
    k.rect(x1 - 47.0f, bottom + 3.0f, x1 - 47.0f + 44.0f * (float)(g.n + 1u) / (float)g.count, y1 - 3.5f, BAR);
    float x = x0 + 10.0f, base = top + 18.0f, hr = base + 6.0f;
    k.bevel(x, hr, x1 - 10.0f, hr + 1.5f, SOFT, true, 0.5f, 0.5f);
    float text = hr + (g.side ? 13.0f : 18.0f), step = g.side ? 12.0f : 14.0f, go = bottom - 6.0f;
    if (g.with) {
        float r = hr + 7.0f;
        g.ring.place(x, x1 - 10.0f, 96.0f, r);
        ring_lines(k, g.ring, 0.5f);
        for (u32 c = 0; c < STORY_CORES; c++) {
            float bx0 = g.ring.x(c), by0 = g.ring.y(c);
            k.rect(bx0, by0, bx0 + g.ring.w, by0 + BOX_H, EDGE);
            k.rect(bx0 + 0.5f, by0 + 0.5f, bx0 + g.ring.w - 0.5f, by0 + BOX_H - 0.5f, c == g.ring.goal ? GOAL : g.ring.lit(c) ? FREE_BOX : SOFT);
        }
        text = r + 92.0f;
        step = 12.5f;
    }
    if (g.note) {                                                         // a table with a border
        float h = 14.0f * (float)g.p.lines + 10.0f;
        k.bevel(x, hr + 8.0f, x1 - 30.0f, hr + 8.0f + h, BACK, false, 1.0f, 1.0f);
        k.bevel(x + 3.0f, hr + 11.0f, x1 - 33.0f, hr + 5.0f + h, SHEET, true, 0.5f, 0.5f);
        text = hr + 23.0f;
    }
    const char* link = "Fire: go on";
    float lw = width(link, 7.0f);
    k.rect(x, go + 1.5f, x + lw, go + 2.0f, ACCENT);
    char t[64];
    u32 n = 0;
    put(t, n, g.p.title); if (!g.side) put(t, n, " - Browser");
    k.text(x0 + 5.0f, y0 + 10.5f, t, BAR_INK, 7.0f, TYPE_HARD_BOLD);
    k.text(x1 - 10.5f, y0 + 9.5f, "x", TEXT_INK, 6.0f, TYPE_HARD);
    for (u32 i = 0; i < nb; i++) k.text(at[i], by + 10.0f, button[i], i == 1u ? DIM : TEXT_INK, 7.0f, TYPE_HARD);
    k.text(x1 - 13.0f, by + 9.5f, "K", GOAL, 7.0f, TYPE_HARD_BOLD);
    if (!g.side) k.text(x0 + 4.0f, loc + 9.0f, "Location", TEXT_INK, 7.0f, TYPE_HARD);
    n = 0;
    put(t, n, "file:///");
    if (g.p.part >= PART_FRED) put(t, n, "disks/index.html");
    else { put(t, n, k_disk[g.core]); put(t, n, g.note ? "/note.html" : "/README.html"); }
    k.text(field + 4.0f, loc + 9.0f, t, TEXT_INK, 7.0f, TYPE_HARD);
    k.text(x, base, g.p.title, HEAD, g.side ? 10.5f : 14.0f, TYPE_HARD_BOLD);
    if (g.with) for (u32 c = 0; c < STORY_CORES; c++) {
        const char* s = STORY_CORE[c].module;
        k.text(g.ring.x(c) + (float)(u32)((g.ring.w - width(s, 7.0f, g.ring.lit(c))) * 0.5f), g.ring.y(c) + 12.5f, s, g.ring.lit(c) ? GOAL_INK : DIM, 7.0f, g.ring.lit(c) ? TYPE_HARD_BOLD : TYPE_HARD);
    }
    lines(k, g, g.note ? x + 10.0f : x, text, step, 7.0f, TYPE_HARD);
    k.text(x, go, link, ACCENT, 7.0f, TYPE_HARD);
    k.text(x0 + 5.0f, y1 - 4.5f, "Document: Done", TEXT_INK, 7.0f, TYPE_HARD);
}

// 2008: a white sheet in a document viewer; soft slopes of colour, round corners, smooth letters.
static void page_2008(Pen& k, Page& g) {
    float x0 = g.side ? 8.0f : 0.0f, y0 = g.side ? 20.0f : 0.0f, x1 = g.side ? 184.0f : 320.0f, y1 = g.side ? 242.0f : 256.0f;
    k.rect(x0, y0, x1, y1, BACK, 0, 40);
    k.rect(x0, y0, x1, y0 + 14.0f, BAR, 0, 34);
    k.rect(x0, y0 + 14.0f, x1, y0 + 30.0f, LIGHT, 0, 24);
    k.rect(x0, y0 + 30.0f, x1, y0 + 30.5f, SHADE);
    float px0 = x0 + (g.side ? 5.0f : 10.0f), px1 = x1 - (g.side ? 5.0f : 10.0f), py0 = y0 + 36.0f, py1 = y1 - 24.0f;
    for (u32 i = 0; i < 3u; i++) {                                        // its shadow
        float d = 2.0f - 0.5f * (float)i;
        k.rect(px0 - d * 0.5f, py0 + d, px1 + d, py1 + d, BACK, 30 + 22 * i, 50 + 22 * i);
    }
    k.rect(px0, py0, px1, py1, PAPER);
    float x = px0 + (g.side ? 9.0f : 14.0f), base = py0 + (g.side ? 19.0f : 20.0f), rule = base + 6.0f;
    k.rect(x, rule, px1 - (x - px0), rule + 0.5f, EDGE);
    k.rect(x, rule - 0.5f, x + 30.0f, rule + 1.0f, ACCENT);
    float text = rule + (g.side ? 15.0f : 19.0f), step = g.side ? 13.0f : 15.5f;
    if (g.with) {
        float r = rule + 6.0f;
        g.ring.place(24.0f, 296.0f, 84.0f, r);
        ring_lines(k, g.ring, 0.5f);
        for (u32 c = 0; c < STORY_CORES; c++) {
            float bx = g.ring.x(c), by = g.ring.y(c);
            k.rect(bx, by, bx + g.ring.w, by + BOX_H, c == g.ring.goal ? GOAL : g.ring.lit(c) ? FREE_BOX : BAR, 0, c == g.ring.goal ? 60 : 26);
        }
        text = r + 91.0f; step = 13.0f;
    }
    float ny = rule + 8.0f, nh = 15.5f * (float)g.p.lines + 10.0f;
    if (g.note) {                                                         // a yellow sticker
        k.rect(x + 1.0f, ny + 1.5f, px1 - 12.5f, ny + nh + 1.5f, EDGE);
        k.rect(x, ny, px1 - 14.0f, ny + nh, SHEET, 0, 14);
        text = ny + 16.0f;
    }
    const char* go = "Fire: go on";
    float gw = width(go, 7.0f, true) + 20.0f, gx = x1 - (g.side ? 6.0f : 10.0f) - gw, gy = y1 - 18.5f;
    k.rect(gx, gy, gx + gw, gy + 7.0f, ACCENT, 0, 30);                    // glossy: the upper half is lighter
    k.rect(gx, gy + 7.0f, gx + gw, gy + 14.0f, ACCENT, 70, 25);
    float cx = (x0 + x1) * 0.5f;
    if (!g.side) k.rect(cx - 24.0f, y0 + 17.0f, cx + 24.0f, y0 + 27.5f, PAPER, 8, 0);

    k.round(gx, gy, gx + gw, gy + 14.0f, 7.0f, BACK, 37);
    if (g.with) for (u32 c = 0; c < STORY_CORES; c++)
        k.round(g.ring.x(c), g.ring.y(c), g.ring.x(c) + g.ring.w, g.ring.y(c) + BOX_H, 4.0f, PAPER);
    static const u8 dot[3] = { GOAL, SHADE, SHADE };                      // the window's buttons
    for (u32 i = 0; i < 3u; i++) k.text(x1 - 13.5f - 10.0f * (float)i, y0 + 10.0f, ".", dot[i], 22.0f, TYPE_BOLD);
    char t[48];
    u32 n = 0;
    if (g.p.part >= PART_FRED) put(t, n, "Disks.pdf");
    else { put(t, n, k_disk[g.core]); put(t, n, g.note ? ":note.pdf" : ":README.pdf"); }
    k.text(g.side ? x0 + 9.0f : cx - width(t, 7.0f, true) * 0.5f, y0 + 10.5f, t, BAR_INK, 7.0f, TYPE_BOLD);
    k.text(x0 + 10.0f, y0 + 25.5f, "File   View   Help", BAR_INK, 6.5f, TYPE_REGULAR);
    if (!g.side) {
        k.text(cx - width(g.place, 6.5f) * 0.5f, y0 + 25.5f, g.place, TEXT_INK, 6.5f, TYPE_REGULAR);
        k.text(x1 - 34.0f, y0 + 25.5f, "100%", BAR_INK, 6.5f, TYPE_REGULAR);
    }
    k.text(x, base, g.p.title, HEAD, g.side ? 10.0f : 13.0f, TYPE_BOLD);
    if (g.with) for (u32 c = 0; c < STORY_CORES; c++) {
        const char* s = STORY_CORE[c].module;
        k.text(g.ring.x(c) + (g.ring.w - width(s, 7.5f, g.ring.lit(c))) * 0.5f, g.ring.y(c) + 12.75f, s, c == g.ring.goal ? GOAL_INK : g.ring.lit(c) ? TEXT_INK : DIM, 7.5f, g.ring.lit(c) ? TYPE_BOLD : TYPE_REGULAR);
    }
    lines(k, g, g.note ? x + 10.0f : x, text, step, 7.5f, TYPE_REGULAR);
    k.text(gx + 10.0f, gy + 10.5f, go, GOAL_INK, 7.0f, TYPE_BOLD);
}

// Today: dark and flat, much room, one colour that counts.
static void page_today(Pen& k, Page& g) {
    float x0 = g.side ? 8.0f : 0.0f, y0 = g.side ? 20.0f : 0.0f, x1 = g.side ? 188.0f : 320.0f, y1 = g.side ? 242.0f : 256.0f;
    k.rect(x0, y0, x1, y1, BACK);
    k.rect(x0, y0, x1, y0 + 20.0f, BAR);
    k.rect(x0, y0 + 19.5f, x1, y0 + 20.0f, EDGE);
    k.rect(x0, y1 - 1.5f, x1, y1, SOFT);                                  // how far, along the bottom
    k.rect(x0, y1 - 1.5f, x0 + (x1 - x0) * (float)(g.n + 1u) / (float)g.count, y1, ACCENT);
    float x = x0 + (g.side ? 12.0f : 24.0f), right = x1 - (g.side ? 12.0f : 24.0f);
    float base = y0 + (g.side ? 41.0f : 46.0f), text = base + (g.side ? 19.0f : 24.0f), step = g.side ? 14.5f : 17.0f, size = g.side ? 7.5f : 8.5f;
    float r = base + 12.0f;
    if (g.with) {
        g.ring.place(24.0f, 296.0f, 84.0f, r);
        ring_lines(k, g.ring, 0.5f);
        for (u32 c = 0; c < STORY_CORES; c++) {
            float bx = g.ring.x(c), by = g.ring.y(c);
            k.rect(bx, by, bx + g.ring.w, by + BOX_H, c == g.ring.goal ? GOAL : g.ring.lit(c) ? FREE_BOX : SOFT);
        }
        text = r + 96.0f; step = 14.0f;
    }
    if (g.note) {                                                         // a card with a line of colour
        k.rect(x, base + 12.0f, right, base + 24.0f + step * (float)g.p.lines, SHEET);
        k.rect(x, base + 12.0f, x + 2.0f, base + 24.0f + step * (float)g.p.lines, ACCENT);
        text = base + 29.0f;
    }
    float key = width("FIRE", 6.5f, true) + 12.0f, gx = right - key - width("Go on", 7.5f) - 6.0f, gy = y1 - 22.0f;
    k.rect(gx, gy, gx + key, gy + 13.0f, LIGHT);
    k.rect(gx + 0.5f, gy + 0.5f, gx + key - 0.5f, gy + 12.5f, SOFT);

    k.round(gx, gy, gx + key, gy + 13.0f, 3.5f, BACK);
    if (g.note) k.round(x, base + 12.0f, right, base + 24.0f + step * (float)g.p.lines, 4.0f, BACK);
    if (g.with) for (u32 c = 0; c < STORY_CORES; c++)
        k.round(g.ring.x(c), g.ring.y(c), g.ring.x(c) + g.ring.w, g.ring.y(c) + BOX_H, 5.0f, BACK);
    const char* disk = g.p.part == PART_README ? "Library" : g.p.part >= PART_FRED ? "Disks" : k_disk[g.core];
    float at = k.text(x, y0 + 13.0f, disk, ACCENT, 7.0f, TYPE_REGULAR);
    at = k.text(at + 4.0f, y0 + 13.0f, "/", DIM, 7.0f, TYPE_REGULAR);
    k.text(at + 4.0f, y0 + 13.0f, g.note ? "note.md" : "README.md", HEAD, 7.0f, TYPE_BOLD);
    k.text(right - width(g.place, 7.0f), y0 + 13.0f, g.place, DIM, 7.0f, TYPE_REGULAR);
    k.text(x, base, g.p.title, HEAD, g.side ? 11.0f : 15.0f, TYPE_BOLD);
    if (g.with) for (u32 c = 0; c < STORY_CORES; c++) {
        const char* s = STORY_CORE[c].module;
        k.text(g.ring.x(c) + (g.ring.w - width(s, 7.5f, g.ring.lit(c))) * 0.5f, g.ring.y(c) + 12.75f, s, g.ring.lit(c) ? GOAL_INK : DIM, 7.5f, g.ring.lit(c) ? TYPE_BOLD : TYPE_REGULAR);
    }
    lines(k, g, g.note ? x + 12.0f : x, text, step, size, TYPE_REGULAR);
    k.text(gx + 6.0f, gy + 9.75f, "FIRE", HEAD, 6.5f, TYPE_BOLD);
    k.text(gx + key + 6.0f, gy + 10.0f, "Go on", BAR_INK, 7.5f, TYPE_REGULAR);
}

u32 story_later(const StoryPage& p, u32 era, u32 n, u32 count, u32 rooms, UiQuad* out, u32 cap, u32* nrect) {
    Pen k = { out, cap, 0, 0, true };
    if (!count) count = 1;
    Page g = { p, n, count, rooms, 0, p.picture >= PIC_MODULES && p.picture <= PIC_FREE, p.picture == PIC_KATHY || p.picture == PIC_FRED,
               p.picture == PIC_NOTE, {}, {} };
    g.core = p.part >= PART_FRED ? 0u : p.part >= PART_FREE ? p.part - (u32)PART_FREE : p.part ? p.part - 1u : 0u;
    g.ring.freed = p.picture == PIC_MODULES ? 31u : p.picture == PIC_FROZEN ? 0u : (1u << g.core) - 1u;
    if (p.picture == PIC_FREE) g.ring.freed |= 1u << g.core;
    g.ring.goal = p.picture == PIC_CORE ? g.core : (u32)STORY_CORES;
    u32 m = 0;
    put(g.place, m, n + 1u); put(g.place, m, era >= 4u ? " / " : " of "); put(g.place, m, count);
    if (era == 2u) page_1991(k, g);
    else if (era == 3u) page_1996(k, g);
    else if (era == 4u) page_2008(k, g);
    else page_today(k, g);
    *nrect = k.nrect;
    return k.ok ? k.n : 0u;
}
