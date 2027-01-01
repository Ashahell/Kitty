// screens.cpp — D353: see screens.h.
#include "screens.h"
#include "font.h"
#include "../roomart/sprites.h"
#include <cstring>

namespace {

// A window: its screen (0 the one behind, 1 the front one), its place there, its size and its rows.
// = title bar to drag by, D depth gadget, t title bar that is fixed, # wall, . floor, * message, X the way out, K Kathy.
struct Win { u8 screen; i16 x, y; u8 w, h; const char* row[12]; };
struct Level { const char* name; const char* tip[2]; u8 n; bool two; Win win[SCR_WINS]; };

#include "screens_levels.h"

i32 dx_of(u8 d) { return d == DIR_E ? 1 : d == DIR_W ? -1 : 0; }
i32 dy_of(u8 d) { return d == DIR_S ? 1 : d == DIR_N ? -1 : 0; }

u8 msg_bit(const Level& l, u32 w, i32 x, i32 y) {   // the messages are numbered in reading order
    u32 n = 0;
    for (u32 i = 0; i < l.n; i++) for (i32 r = 0; r < l.win[i].h; r++) for (i32 c = 0; c < l.win[i].w; c++) {
        if (l.win[i].row[r][c] != '*') continue;
        if (i == w && r == y && c == x) return (u8)(1u << n);
        n++;
    }
    return 0;
}
u32 msg_all(const Level& l) {
    u32 n = 0;
    for (u32 i = 0; i < l.n; i++) for (u32 r = 0; r < l.win[i].h; r++) for (u32 c = 0; c < l.win[i].w; c++) n += l.win[i].row[r][c] == '*' ? 1u : 0u;
    return n;
}
}  // namespace

void scr_take(u32 level, ScrState& s) {
    const Level& l = k_level[level];
    char c = 0;
    u8 w = scr_top(level, s, s.kx, s.ky, &c);
    if (c == '*') s.got = (u8)(s.got | msg_bit(l, w, s.kx - s.x[w], s.ky - s.y[w] - (l.win[w].screen ? s.slide : 0)));
}
const char* scr_run(u32 level) { return k_run[level]; }
const char* scr_rows(u32 level, u32 win, u32 row) { return k_level[level].win[win].row[row]; }
void scr_shape(u32 level, ScrShape* out) {
    const Level& l = k_level[level];
    std::memset(out, 0, sizeof *out);
    out->n = l.n;
    out->two = l.two;
    out->msgs = (u8)msg_all(l);
    for (u32 i = 0; i < l.n; i++) {
        out->screen[i] = l.win[i].screen;
        out->w[i] = l.win[i].w;
        out->h[i] = l.win[i].h;
        for (const char* c = l.win[i].row[0]; *c; c++) out->drag[i] = out->drag[i] || *c == '=';
    }
}

u8 scr_top(u32 level, const ScrState& s, i32 x, i32 y, char* c) {
    const Level& l = k_level[level];
    *c = 0;
    if (x < 0 || y < 0 || x >= (i32)SCR_W || y >= (i32)SCR_H) return SCR_NONE;
    for (u32 screen = l.two ? 1 : 0; ; screen--) {
        i32 sy = screen ? y - s.slide : y;
        if (sy >= 0) {
            for (u32 i = 0; i < l.n; i++) {
                u8 w = s.order[i];
                const Win& win = l.win[w];
                i32 wx = x - s.x[w], wy = sy - s.y[w];
                if (win.screen != screen || wx < 0 || wy < 0 || wx >= win.w || wy >= win.h) continue;
                *c = win.row[wy][wx];
                return w;
            }
            *c = screen && !sy ? '=' : 0;        // its title bar; the rest of a screen is no floor
            return screen ? SCR_FRONT : SCR_BACK;
        }
    }
}

bool scr_open(u32 level, const ScrState& s) { return s.got == (1u << msg_all(k_level[level])) - 1u; }

bool scr_walk(u32 level, ScrState& s, u8 dir) {
    char c = 0;
    i32 x = s.kx + dx_of(dir), y = s.ky + dy_of(dir);
    scr_top(level, s, x, y, &c);
    if (!c || c == '#' || c == 't') return false;
    s.kx = (u8)x;
    s.ky = (u8)y;
    scr_take(level, s);
    return true;
}

// The window or the screen goes one cell with her on it. Windows stay on their screen, and she stays on top.
bool scr_drag(u32 level, ScrState& s, u8 dir) {
    const Level& l = k_level[level];
    char c = 0;
    u8 w = scr_top(level, s, s.kx, s.ky, &c);
    if (c != '=') return false;
    ScrState to = s;
    i32 dx = dx_of(dir), dy = dy_of(dir);
    if (w == SCR_FRONT) {
        if (!dy || s.slide + dy < 0 || s.slide + dy >= (i32)SCR_H) return false;
        to.slide = (i16)(s.slide + dy);
    } else {
        i32 x = s.x[w] + dx, y = s.y[w] + dy;
        if (x < 0 || y < 1 || x + l.win[w].w > (i32)SCR_W || y + l.win[w].h > (i32)SCR_H) return false;
        to.x[w] = (i16)x;
        to.y[w] = (i16)y;
    }
    to.kx = (u8)(s.kx + dx);
    to.ky = (u8)(s.ky + dy);
    if (scr_top(level, to, to.kx, to.ky, &c) != w) return false;
    s = to;
    return true;
}

// Intuition's rule for its depth gadget, but she does it by hand (D355): to the back when nothing is in front of it, otherwise to the front.
bool scr_depth(u32 level, ScrState& s) {
    const Level& l = k_level[level];
    char c = 0;
    u8 w = scr_top(level, s, s.kx, s.ky, &c);
    if (c != 'D') return false;
    ScrState to = s;
    u32 at = 0;
    bool covered = false;                        // by a window in front of it: then it comes to the front
    const Win& a = l.win[w];
    while (s.order[at] != w) {
        u8 o = s.order[at++];
        const Win& b = l.win[o];
        covered = covered || (a.screen == b.screen && s.x[w] < s.x[o] + b.w && s.x[o] < s.x[w] + a.w && s.y[w] < s.y[o] + b.h && s.y[o] < s.y[w] + a.h);
    }
    if (!covered) { for (u32 i = at; i + 1u < l.n; i++) to.order[i] = s.order[i + 1u]; to.order[l.n - 1u] = w; }
    else { for (u32 i = at; i > 0; i--) to.order[i] = s.order[i - 1u]; to.order[0] = w; }
    if (scr_top(level, to, s.kx, s.ky, &c) != w) return false;    // she would be under another one
    s = to;
    return true;
}

void scr_start(u32 level, ScrState& s) {
    const Level& l = k_level[level];
    std::memset(&s, 0, sizeof s);
    for (u32 i = 0; i < l.n; i++) {
        const Win& w = l.win[i];
        s.x[i] = w.x;
        s.y[i] = w.y;
        s.order[l.n - 1u - i] = (u8)i;           // the last in the list is in front
        for (u32 r = 0; r < w.h; r++) for (u32 c = 0; c < w.w; c++) if (w.row[r][c] == 'K') { s.kx = (u8)(w.x + (i32)c); s.ky = (u8)(w.y + (i32)r); }
    }
    s.face = DIR_E;
}

void scr_load(ScrGame& g, u32 level) {
    u32 ticks = g.ticks;
    std::memset(&g, 0, sizeof g);
    g.ticks = ticks;
    g.level = (u8)(level < SCR_LEVELS ? level : SCR_LEVELS - 1u);
    g.moved = g.shoved = SCR_NONE;
    scr_start(g.level, g.s);
}
void scr_init(ScrGame& g, u32 level) { g.ticks = 0; scr_load(g, level); }

static void keep(ScrGame& g) {
    if (g.nundo == SCR_UNDO) { std::memmove(g.undo, g.undo + 1, sizeof(ScrState) * (SCR_UNDO - 1)); g.nundo--; }
    g.undo[g.nundo++] = g.s;
}

void scr_tick(ScrGame& g, u8 dir, bool fire, bool back, bool again, bool help) {
    g.event = SE_NONE;
    g.noise = 0;
    bool press = fire && !g.fired;
    g.fired = fire;
    if (g.done) return;
    g.ticks++;
    if (!fire) {
        if (g.held) g.hint.kind = SH_NONE;       // she moved something: the hint is over
        g.held = 0;
    }
    if (g.left) g.left--;
    if (!g.left) g.shoved = SCR_NONE;
    g.strain = 0;
    if (g.out) {
        if (++g.wait < 60) return;
        if (g.level + 1u >= SCR_LEVELS) {        // D355: the pointer comes and moves the window she stands on
            g.wake++;
            if (g.wake == 1) { g.event = SE_WAKE; g.noise = 1u << SN_WON; }
            if (g.wake == SCR_WAKE_CLICK || g.wake == SCR_WAKE_STOP) g.noise = 1u << SN_CLICK;
            if (g.wake == SCR_WAKE) { g.done = 1; g.event = SE_DONE; }
            return;
        }
        scr_load(g, g.level + 1u);
        g.event = SE_LEVEL;
        return;
    }
    if (again && (g.begun || g.moves)) { scr_load(g, g.level); g.event = SE_AGAIN; g.noise = 1u << SN_UNDO; return; }
    if (back && g.nundo) {
        g.s = g.undo[--g.nundo];
        g.hint.kind = SH_NONE;
        g.left = 0;
        g.shoved = SCR_NONE;
        g.event = SE_UNDO;
        g.noise = 1u << SN_UNDO;
        return;
    }
    if (help && !g.left) { scr_hint(g); g.event = SE_HINT; }
    scr_hint_tick(g);
    if (press) {
        ScrState was = g.s;
        char c = 0;
        scr_top(g.level, g.s, g.s.kx, g.s.ky, &c);
        if (c == 'D' && !g.left) {
            bool ok = scr_depth(g.level, g.s);
            if (ok) {
                ScrState now = g.s;
                g.s = was;
                keep(g);
                g.s = now;
                g.moves++;
                g.hint.kind = SH_NONE;
                g.shoved = scr_top(g.level, g.s, g.s.kx, g.s.ky, &c);
                for (g.under = 0; was.order[g.under] != g.shoved;) g.under++;
                g.moved = SCR_NONE;
                g.left = SCR_SHOVE;
                g.dx = g.dy = 1;
            }
            g.noise |= 1u << (ok ? SN_DEPTH : SN_STUCK);
            return;
        }
    }
    if (g.left || !dir) return;
    u8 d = dir & DIR_N ? DIR_N : dir & DIR_S ? DIR_S : dir & DIR_W ? DIR_W : DIR_E;
    g.s.face = d == DIR_W || d == DIR_E ? d : g.s.face;
    ScrState was = g.s;
    char c = 0;
    u8 on = scr_top(g.level, g.s, g.s.kx, g.s.ky, &c);
    bool open = scr_open(g.level, g.s);
    if (fire && c == 'D') return;
    if (fire && c == '=') {
        g.strain = d;
        if (!scr_drag(g.level, g.s, d)) { if (g.ticks % 16u == 0) g.noise |= 1u << SN_STUCK; return; }
        if (!g.held) { ScrState now = g.s; g.s = was; keep(g); g.s = now; g.held = 1; g.moves++; }
        g.moved = on;
        g.noise |= 1u << SN_DRAG;
    } else {
        if (!scr_walk(g.level, g.s, d)) return;
        g.moved = SCR_NONE;
        if (g.s.got != was.got) { g.noise |= 1u << SN_MSG; g.hint.kind = SH_NONE; }
        if (!open && scr_open(g.level, g.s)) g.noise |= 1u << SN_OPEN;
        scr_top(g.level, g.s, g.s.kx, g.s.ky, &c);
        if (c == 'X' && scr_open(g.level, g.s)) { g.out = 1; g.wait = 0; g.event = SE_OUT; g.noise |= 1u << SN_OUT; }
        g.begun = 1;
    }
    g.left = SCR_STEP;
    g.dx = (u8)(dx_of(d) + 1);
    g.dy = (u8)(dy_of(d) + 1);
}

// --- the picture: Workbench 2, grey with light and dark edges ---------------------------
const u8 SCR_COLOUR[16][3] = {
    { 170, 170, 170 }, { 0, 0, 0 }, { 255, 255, 255 }, { 102, 136, 187 }, { 85, 85, 85 }, { 136, 136, 136 }, { 200, 200, 200 }, { 52, 70, 104 },
    { 38, 38, 46 }, { 255, 136, 0 }, { 70, 160, 90 }, { 255, 221, 85 }, { 190, 60, 50 }, { 255, 255, 255 }, { 120, 150, 196 }, { 58, 58, 70 } };

namespace {
constexpr u8 GREY = 0, BLACK = 1, WHITE = 2, BLUE = 3, DARK = 4, MID = 5, PALE = 6, FRONT = 7, BACK = 8, ORANGE = 9, GREEN = 10, YELLOW = 11, RED = 12, FRONT2 = 14, BACK2 = 15;
constexpr i32 TOP = 18, BOTTOM = TOP + (i32)(SCR_H * SCR_CELL), C = (i32)SCR_CELL;

struct Pen { UiQuad* out; u32 cap, n; bool fits; i32 y0; UiFrame* f; };   // y0: nothing is drawn above it
void flush(Pen& p) {
    if (p.n + p.f->nquad > p.cap) p.fits = false;
    else { std::memcpy(p.out + p.n, p.f->quads, p.f->nquad * sizeof(UiQuad)); p.n += p.f->nquad; }
    p.f->nrect = p.f->nquad = 0;
}
void rect(Pen& p, i32 x0, i32 y0, i32 x1, i32 y1, u8 pal) {
    if (x0 < 0) x0 = 0;
    if (y0 < p.y0) y0 = p.y0;
    if (x1 > (i32)UI_W) x1 = (i32)UI_W;
    if (y1 > BOTTOM && p.y0) y1 = BOTTOM;
    if (x1 <= x0 || y1 <= y0) return;
    frame_rect(p.f, (float)x0, (float)y0, (float)x1, (float)y1, pal);
    if (p.f->nquad == UI_QUAD_MAX) flush(p);
}
void text(Pen& p, float x, float y, const char* t, u8 pal) { page_text(p.f, x, y, t, pal); flush(p); }
void mid(Pen& p, float y, const char* t, u8 pal) { text(p, 160.0f - (float)std::strlen(t) * (float)FONT_GLYPH_W / 2.0f, y, t, pal); }

void bar(Pen& p, i32 x, i32 y, i32 w, bool drag, bool on) {      // stripes: it can be dragged
    rect(p, x, y, x + w, y + C, !drag ? DARK : on ? BLUE : PALE);
    if (!drag) {                                                 // no floor: a wall, with a thin line for the window she is in
        rect(p, x, y, x + w, y + 2, on ? BLUE : MID);
        for (i32 k = 0; k < w; k += C) rect(p, x + k, y, x + k + 2, y + C, MID);
        rect(p, x, y + C - 2, x + w, y + C, BLACK);
    }
    if (drag) for (i32 k = 4; k < 13; k += 3) rect(p, x + 2, y + k, x + w - 2, y + k + 1, on ? WHITE : DARK);
}
void cell(Pen& p, char c, i32 x, i32 y, bool on, bool open, u32 ticks) {
    if (c == '#') {
        rect(p, x, y, x + C, y + C, DARK);
        rect(p, x, y, x + C, y + 2, MID);
        rect(p, x, y, x + 2, y + C, MID);
        rect(p, x, y + C - 2, x + C, y + C, BLACK);
    } else if (c == '*') {                                       // a message: an envelope
        i32 k = ticks / 12u % 4u == 0 ? 1 : 0;
        rect(p, x + 2, y + 4 - k, x + 14, y + 13 - k, BLACK);
        rect(p, x + 3, y + 5 - k, x + 13, y + 12 - k, YELLOW);
        rect(p, x + 4, y + 6 - k, x + 6, y + 7 - k, BLACK);
        rect(p, x + 10, y + 6 - k, x + 12, y + 7 - k, BLACK);
        rect(p, x + 6, y + 7 - k, x + 10, y + 9 - k, BLACK);
    } else if (c == 'X') {
        rect(p, x, y, x + C, y + C, open ? (ticks / 12u % 2u ? GREEN : WHITE) : BLACK);
        rect(p, x + 2, y + 2, x + 14, y + 16, open ? BLACK : RED);
        if (open) { rect(p, x + 4, y + 8, x + 12, y + 10, GREEN); rect(p, x + 8, y + 5, x + 10, y + 13, GREEN); }
        else rect(p, x + 4, y + 8, x + 12, y + 10, WHITE);
    } else if (c == 'D') {                                       // two sheets, one over the other
        rect(p, x, y, x + C, y + C, MID);                        // D355: dead, all grey, with a corner to take hold of
        rect(p, x, y, x + 1, y + C, BLACK);
        rect(p, x + 3, y + 3, x + 10, y + 10, DARK);
        rect(p, x + 4, y + 4, x + 9, y + 9, MID);
        rect(p, x + 6, y + 6, x + 13, y + 13, DARK);
        rect(p, x + 7, y + 7, x + 12, y + 12, GREY);
        if (on) { rect(p, x + 1, y + 13, x + 5, y + 15, ORANGE); rect(p, x + 1, y + 10, x + 3, y + 13, ORANGE); }
    }
}
void frame(Pen& p, i32 x0, i32 y0, i32 x1, i32 y1, u8 pal) {
    rect(p, x0, y0, x1, y0 + 2, pal);
    rect(p, x0, y1 - 2, x1, y1, pal);
    rect(p, x0, y0, x0 + 2, y1, pal);
    rect(p, x1 - 2, y0, x1, y1, pal);
}
void screen(Pen& p, i32 y, u8 own, u8 own2, bool two, bool on) {
    rect(p, 0, y, (i32)UI_W, BOTTOM, own);
    for (i32 r = 0; r < (i32)SCR_H; r++) for (i32 c = r & 1; c < (i32)SCR_W; c += 2) rect(p, c * C + 7, y + r * C + 7, c * C + 9, y + r * C + 9, own2);
    bar(p, 0, y, (i32)UI_W, two, on);
    rect(p, 0, y + C - 1, (i32)UI_W, y + C, BLACK);
    if (two) rect(p, 0, y, (i32)UI_W, y + 1, WHITE);
}
}  // namespace

u32 scr_frame(const ScrGame& g, UiQuad* out, u32 cap, u32* nrect) {
    static UiFrame f = {};                       // off the AROS stack
    const ScrState& s = g.s;
    const Level& l = k_level[g.level];
    f.nrect = f.nquad = 0;
    Pen p = { out, cap, 0, true, 0, &f };
    rect(p, 0, 0, (i32)UI_W, (i32)UI_H, BACK);
    p.y0 = TOP;
    i32 back = (i32)(g.left * SCR_CELL / SCR_STEP), ox = -((i32)g.dx - 1) * back, oy = -((i32)g.dy - 1) * back;
    if (!g.left) ox = oy = 0;
    if (g.moved != SCR_NONE && g.left) {         // D355: she pushes: it sticks, then it gives way with a jerk
        static const i32 jerk[SCR_STEP + 1] = { 0, 1, 2, 5, 10, 14, 15, 16, 16 };
        ox = -((i32)g.dx - 1) * jerk[g.left];
        oy = -((i32)g.dy - 1) * jerk[g.left];
    }
    i32 lift = 0;                                // up off the others, over or under them, and down
    if (g.shoved != SCR_NONE && g.left) { i32 t = (i32)SCR_SHOVE - g.left; lift = t < 7 ? t : 14 - t; }
    u8 order[SCR_WINS] = {};
    for (u32 i = 0; i < l.n; i++) order[i] = s.order[i];
    if (lift && g.left > SCR_SHOVE / 2) {        // it has not changed places yet
        u32 k = 0;
        for (u32 i = 0; i < l.n; i++) if (s.order[i] != g.shoved) order[k++] = s.order[i];
        for (u32 i = l.n - 1u; i > g.under; i--) order[i] = order[i - 1u];
        order[g.under] = g.shoved;
    }
    bool open = scr_open(g.level, s);
    char c = 0;
    u8 on = scr_top(g.level, s, s.kx, s.ky, &c);
    i32 gx = 0, gy = 0;                          // D355: the pointer moves her window to the middle
    if (g.wake && on < l.n) {
        i32 t = g.wake < SCR_WAKE_CLICK ? 0 : g.wake > SCR_WAKE_STOP ? (i32)(SCR_WAKE_STOP - SCR_WAKE_CLICK) : (i32)(g.wake - SCR_WAKE_CLICK);
        const Win& w = l.win[on];
        gx = (((i32)UI_W - w.w * C) / 2 - s.x[on] * C) * t / (i32)(SCR_WAKE_STOP - SCR_WAKE_CLICK);
        gy = (((i32)SCR_H - w.h) * C / 2 - (s.y[on] + (w.screen ? s.slide : 0)) * C) * t / (i32)(SCR_WAKE_STOP - SCR_WAKE_CLICK);
        for (u32 i = 0, k = 1; i < l.n; i++) if (s.order[i] != on) order[k++] = s.order[i];
        order[0] = on;
        ox = gx;
        oy = gy;
    }
    bool dark = g.wake >= SCR_WAKE_STOP + 20u;   // it sees no other window
    for (u32 n = 0; n < (l.two ? 2u : 1u); n++) {
        i32 sy = n ? s.slide * C + (g.moved == SCR_FRONT ? oy : 0) : 0;
        if (dark) rect(p, 0, TOP, (i32)UI_W, BOTTOM, BLACK);
        else screen(p, TOP + sy, n ? FRONT : l.two ? BACK : FRONT, n ? FRONT2 : l.two ? BACK2 : FRONT2, n > 0, n && on == SCR_FRONT);
        for (u32 i = l.n; i-- > 0;) {            // from the back to the front
            u8 w = order[i];
            const Win& win = l.win[w];
            if (win.screen != n || (dark && w != on)) continue;
            bool moves = g.wake ? on == w : g.moved == w;
            i32 x = s.x[w] * C + (moves ? ox : 0), y = TOP + sy + s.y[w] * C + (moves ? oy : 0) - (w == g.shoved ? lift : 0), x1 = x + win.w * C, y1 = y + win.h * C;
            if (w == g.shoved && lift) rect(p, x + 3, y + lift + 3, x1 + 3, y1 + lift + 3, BLACK);   // its shadow
            rect(p, x, y, x1, y1, GREY);
            for (i32 r = 0; r < win.h; r++) {
                for (i32 k = 0; k < win.w; k++) {
                    char t = win.row[r][k];
                    if (t == '=' || t == 't') {
                        i32 k0 = k;
                        while (k + 1 < win.w && win.row[r][k + 1] == t) k++;
                        bar(p, x + k0 * C, y + r * C, (k - k0 + 1) * C, t == '=', on == w);
                        continue;
                    }
                    if (t == '*' && (s.got & msg_bit(l, w, k, r))) t = '.';
                    cell(p, t, x + k * C, y + r * C, on == w, open, g.ticks);
                }
            }
            rect(p, x, y, x1, y + 1, WHITE);
            rect(p, x, y, x + 1, y1, WHITE);
            rect(p, x, y1 - 1, x1, y1, BLACK);
            rect(p, x1 - 1, y, x1, y1, BLACK);
            if (g.moved == w && g.left > 2 && !g.wake) for (i32 k = 0; k < 3; k++) {   // dust behind it
                i32 b = (i32)SCR_STEP - g.left, d = 3 + b + k * 4, side = k * 5 + b;
                i32 px = g.dx == 2 ? x - d : g.dx == 0 ? x1 + d - 2 : x + 6 + side * 3, py = g.dy == 2 ? y - d : g.dy == 0 ? y1 + d - 2 : y1 - 3 - side;
                rect(p, px, py, px + 3 - b / 4, py + 3 - b / 4, WHITE);
            }
        }
    }
    i32 kx = s.kx * C + ox, ky = TOP + s.ky * C + oy - lift;
    i32 lean = 0, low = 0;                       // D355: she leans into it; up or down she bends her back
    bool stuck = g.strain && !g.left;
    if (g.strain || (g.moved != SCR_NONE && g.left)) {
        lean = g.strain == DIR_E || (!g.strain && g.dx == 2) ? 1 : g.strain == DIR_W || (!g.strain && g.dx == 0) ? -1 : 0;
        low = lean ? 0 : 3;
        if (stuck) kx += (i32)(g.ticks / 3u % 2u);
    }
    if (g.shoved != SCR_NONE && g.left) low = lift / 2;
    for (i32 r = 0; r < 12; r++) for (i32 k = 0; k < 12;) {      // Kathy
        bool flip = s.face == DIR_W;
        char ch = k_kitty[r][flip ? 11 - k : k];
        i32 k0 = k;
        while (k < 12 && k_kitty[r][flip ? 11 - k : k] == ch) k++;
        i32 sx = kx + lean * (11 - r) / 2, y0 = low + (r * (16 - low) + 6) / 12, y1 = low + ((r + 1) * (16 - low) + 6) / 12;
        if (ch != '.') rect(p, sx + (k0 * 16 + 6) / 12, ky + y0, sx + (k * 16 + 6) / 12, ky + y1, ch == 'k' ? BLACK : ch == 'w' ? WHITE : ORANGE);
    }
    if (g.wake) {                                // the pointer: in from the corner, onto her window's title bar
        static const char* const arrow[11] = { "k..........", "kk.........", "krk........", "krrk.......", "krrrk......", "krrrrk.....", "krrrrrk....", "krrrkkkk...", "krkrrk.....", "kk.krrk....", "....kkk...." };
        i32 tx = on < l.n ? s.x[on] * C + l.win[on].w * C / 2 : 160, ty = on < l.n ? TOP + (s.y[on] + (l.win[on].screen ? s.slide : 0)) * C + 6 : 100;
        i32 t = g.wake < SCR_WAKE_CLICK - 10u ? g.wake : (i32)SCR_WAKE_CLICK - 10, all = (i32)SCR_WAKE_CLICK - 10;
        i32 px = 300 + (tx - 300) * t / all + gx, py = TOP + 10 + (ty - TOP - 10) * t / all + gy;
        for (i32 r = 0; r < 11; r++) for (i32 k = 0; k < 11;) {
            i32 k0 = k;
            char ch = arrow[r][k];
            while (k < 11 && arrow[r][k] == ch) k++;
            if (ch != '.') rect(p, px + k0, py + r, px + k, py + r + 1, ch == 'k' ? BLACK : RED);
        }
    }
    const ScrHint& h = g.hint;
    bool shows = h.kind >= SH_WINDOW && h.kind <= SH_OUT && !g.out;
    if (shows && g.ticks / 12u % 3u) {           // D354: where to stand, and where the window comes
        i32 x = h.x * C, y = TOP + h.y * C;
        frame(p, x, y, x + C, y + C, YELLOW);
        if (h.kind == SH_WINDOW) {
            const Win& w = l.win[h.win];
            i32 wx = h.to.x[h.win] * C, wy = TOP + (h.to.y[h.win] + (w.screen ? h.to.slide : 0)) * C;
            frame(p, wx, wy, wx + w.w * C, wy + w.h * C, YELLOW);
        }
        if (h.kind == SH_SCREEN) frame(p, 0, TOP + h.to.slide * C, (i32)UI_W, TOP + (h.to.slide + 1) * C, YELLOW);
    }
    p.y0 = 0;
    if (g.done) { rect(p, 40, 92, 280, 146, BLACK); rect(p, 42, 94, 278, 144, BLUE); }
    flush(p);
    *nrect = p.n;                                // rects first, then text
    text(p, 4, 5, l.name, ORANGE);
    char n[16] = "messages 0/0";
    u32 got = 0;
    for (u32 b = s.got; b; b &= b - 1u) got++;
    n[9] = (char)('0' + got);
    n[11] = (char)('0' + msg_all(l));
    text(p, 220, 5, n, open ? GREEN : WHITE);
    if (g.done) { mid(p, 102, "All seven levels done!", WHITE); mid(p, 122, "fire: to the village", YELLOW); }
    const char* line = g.out ? "Out!" : open ? "The way out is open" : l.tip[g.ticks / 150u % 2u];
    if (!g.out && c == '=') line = on == SCR_FRONT ? "hold FIRE + up/down: push the screen" : "hold FIRE + arrow: push the window";
    if (!g.out && c == 'D') line = "The gadget is dead. FIRE: shove it";
    if (g.wake) line = g.wake < SCR_WAKE_CLICK ? "What is that?" : dark ? "Everything else is dark" : "She isn't pushing!";
    if (!g.out && h.kind) {
        static const char* const dir[4] = { "At the square: hold FIRE, first up", "At the square: hold FIRE, first down", "At the square: hold FIRE, first left", "At the square: hold FIRE, first right" };
        line = h.kind == SH_SEARCH ? "Thinking..." : h.kind == SH_FAR ? "Too far off. Undo, or R: again" : h.kind == SH_DEPTH ? "Go to the square and press FIRE" :
               h.kind == SH_MSG ? "You can walk to a message" : h.kind == SH_OUT ? "You can walk out" : dir[h.dir == DIR_N ? 0 : h.dir == DIR_S ? 1 : h.dir == DIR_W ? 2 : 3];
    }
    mid(p, 231, line, h.kind && !g.out ? YELLOW : open ? GREEN : WHITE);
    if (!g.wake) mid(p, 243, "H: hint  Backspace: undo  R: again", FRONT2);
    if (!p.fits) { *nrect = 0; return 0; }
    return p.n;
}
