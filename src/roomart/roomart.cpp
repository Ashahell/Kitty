// roomart.cpp — M4l (D275, D276): the flat room with artwork, for the chapters
// before the 3D ones. Pure like roomview: it reads the World and fills the
// caller's rect array. No platform call, no Vulkan, no allocation, no write to
// the World. The palette entries are the renderer's 32-entry uniform's upper
// half (16..31): the era's colours in 16..23, the System's own in 24..31.
//
// The drawing order is the floor, the walls, the goal, the gates, the
// requesters, the entities, the clones, Kitty and the border — later rects on
// top. Every rect is a whole logical pixel; a sprite is 12 x 12 art pixels over
// its cell, art pixel n at (n * cell + 6) / 12 from the cell's corner.
#include "roomart.h"
#include "sprites.h"
#include "roomview.h"
#include "flowfield.h"

namespace {

// The era's palette entries, per letter (D276's table): floor, dot, wall,
// brick, lit, dark, k, w, m, a, b. Letter r is 24 everywhere; letter c is the
// sprite's own colour; '.' draws nothing.
struct EraArt {
    u8 floor, dot, wall, brick, lit, dark, k, w, m, a, b;
};
constexpr EraArt k_era1 = { 16, 18, 17, 16, 17, 18, 18, 17, 16, 19, 18 };
constexpr EraArt k_era2 = { 21, 16, 16, 21, 18, 17, 17, 18, 19, 22, 23 };

// The frame being built: the World, the caller's rects, the layout and the
// "a rect did not fit" flag.
struct ArtView {
    const World& w;
    ArtFrame* out;
    u32 cell, ox, oy;
    bool full;
};

// One rect, in whole pixels. A rect without width or height is left out; a rect
// at the capacity writes nothing and sets the flag. uv and pad stay 0.
bool add_rect(ArtView& v, u32 x0, u32 y0, u32 x1, u32 y1, u8 pal) {
    if (x1 <= x0 || y1 <= y0) return true;
    if (v.out->n >= v.out->cap) { v.full = true; return false; }
    UiQuad& q = v.out->q[v.out->n++];
    q.x0 = (float)x0; q.y0 = (float)y0; q.x1 = (float)x1; q.y1 = (float)y1;
    q.u0 = 0.0f; q.v0 = 0.0f; q.u1 = 0.0f; q.v1 = 0.0f;
    q.pal = pal;
    q.pad[0] = 0; q.pad[1] = 0; q.pad[2] = 0;
    return true;
}

// part(cell, x0, y0, x1, y1) at the cell corner (cx, cy): the art pixels
// x0..x1, y0..y1, end not included, as one rect.
bool add_part(ArtView& v, u32 cx, u32 cy, u32 x0, u32 y0, u32 x1, u32 y1, u8 pal) {
    u32 px = v.cell, x0p = cx + (x0 * px + 6) / 12, x1p = cx + (x1 * px + 6) / 12;
    u32 y0p = cy + (y0 * px + 6) / 12, y1p = cy + (y1 * px + 6) / 12;
    return add_rect(v, x0p, y0p, x1p, y1p, pal);
}

u8 letter_pal(char ch, u32 own, const EraArt& ec) {
    switch (ch) {
    case 'k': return ec.k;
    case 'w': return ec.w;
    case 'm': return ec.m;
    case 'a': return ec.a;
    case 'b': return ec.b;
    case 'r': return 24;
    default:  return (u8)own;   // 'c'
    }
}

// One sprite: row by row, one rect for each run of the same letter. (cx, cy)
// is the sprite's corner; `own` is the colour of letter c.
void draw_sprite(ArtView& v, u32 cx, u32 cy, const char* const* rows, u32 own,
                 const EraArt& ec) {
    for (u32 ay = 0; ay < 12; ay++) {
        const char* row = rows[ay];
        u32 ax = 0;
        while (ax < 12) {
            char ch = row[ax];
            if (ch == '.') { ax++; continue; }
            u32 ax0 = ax;
            while (ax < 12 && row[ax] == ch) ax++;
            add_part(v, cx, cy, ax0, ay, ax, ay + 1, letter_pal(ch, own, ec));
        }
    }
}

// The cell corner of grid cell (gx, gy), in logical pixels.
u32 cell_x(const ArtView& v, u32 gx) { return v.ox + gx * v.cell; }
u32 cell_y(const ArtView& v, u32 gy) { return v.oy + gy * v.cell; }
// The same for a glide position (roomview.h), on the nearest pixel.
u32 at_px(float at, u32 origin, u32 cell) { return origin + (u32)(at * (float)cell + 0.5f); }

}  // namespace

bool art_room(const World& w, u32 w_, u32 h_, u32 era, bool recording, ArtFrame* out,
              const RoomGlide* gl) {
    out->n = 0;
    if (era != 1 && era != 2) return false;
    if (w.head.flags & WF_LOCKS) return false;   // rooms with pedestals are 3D
    RoomLayout lay;
    if (!room_layout(w_, h_, &lay)) return false;
    ArtView v = { w, out, lay.cell, lay.ox, lay.oy, false };
    const EraArt& ec = (era == 1) ? k_era1 : k_era2;
    // 1. floor: one rect over the whole room, then each open cell's dot and
    // its shadows (outside the room counts as open).
    add_rect(v, v.ox, v.oy, v.ox + w_ * v.cell, v.oy + h_ * v.cell, ec.floor);
    for (u32 y = 0; y < h_; y++) {
        for (u32 x = 0; x < w_; x++) {
            if (sim_wall_at(w, x, y)) continue;
            if (era == 1) {
                add_part(v, cell_x(v, x), cell_y(v, y), 5, 5, 6, 6, ec.dot);
            } else {
                add_part(v, cell_x(v, x), cell_y(v, y), 0, 0, 12, 1, ec.dot);
                add_part(v, cell_x(v, x), cell_y(v, y), 0, 1, 1, 12, ec.dot);
            }
            if (y > 0 && sim_wall_at(w, x, y - 1))
                add_part(v, cell_x(v, x), cell_y(v, y), 0, 0, 12, 1, ec.dark);
            if (x > 0 && sim_wall_at(w, x - 1, y))
                add_part(v, cell_x(v, x), cell_y(v, y), 0, 0, 1, 12, ec.dark);
        }
    }
    // 2. walls: the whole cell, then the era's brick; era 2 adds the lit and
    // dark edges where the neighbour is not a wall.
    for (u32 y = 0; y < h_; y++) {
        for (u32 x = 0; x < w_; x++) {
            if (!sim_wall_at(w, x, y)) continue;
            u32 cx = cell_x(v, x), cy = cell_y(v, y);
            add_part(v, cx, cy, 0, 0, 12, 12, ec.wall);
            if (era == 1) {
                add_part(v, cx, cy, 0, 5, 12, 6, ec.brick);
                add_part(v, cx, cy, 0, 11, 12, 12, ec.brick);
                add_part(v, cx, cy, 5, 0, 6, 5, ec.brick);
                add_part(v, cx, cy, 11, 6, 12, 11, ec.brick);
            } else {
                add_part(v, cx, cy, 0, 0, 12, 1, 20);
                add_part(v, cx, cy, 0, 1, 1, 12, 20);
                add_part(v, cx, cy, 1, 11, 12, 12, 21);
                add_part(v, cx, cy, 11, 1, 12, 11, 21);
                bool up = y == 0 || !sim_wall_at(w, x, y - 1);
                bool left = x == 0 || !sim_wall_at(w, x - 1, y);
                bool down = y + 1 >= h_ || !sim_wall_at(w, x, y + 1);
                bool right = x + 1 >= w_ || !sim_wall_at(w, x + 1, y);
                if (up) add_part(v, cx, cy, 0, 0, 12, 1, ec.lit);
                if (left) add_part(v, cx, cy, 0, 0, 1, 12, ec.lit);
                if (down) add_part(v, cx, cy, 0, 11, 12, 12, ec.dark);
                if (right) add_part(v, cx, cy, 11, 0, 12, 12, ec.dark);
            }
        }
    }
    // 3. goal, gates and requesters
    if (w.pad[0].kind == K_GOAL)
        draw_sprite(v, cell_x(v, w.pad[0].x), cell_y(v, w.pad[0].y), k_goal, 0, ec);
    for (u32 g = 0; g < MAX_GATES; g++) {
        const GateRec& gr = w.gate[g];
        if (gr.pos == 0) continue;
        u32 gx = gr.pos & 0xFFFFu;
        u32 gy = gr.pos >> 16;
        bool open = gate_open(w, g);
        const char* const* sprite;
        u32 own;
        if (gr.kind == G_SEMA) {
            sprite = open ? k_open : k_sema;
            own = 29;
        } else if (gr.kind == G_MUTEX) {
            sprite = open ? k_open : k_mutex;
            own = ec.a;
        } else if (gr.kind == G_REQUESTER) {
            sprite = open ? k_open : k_ask;
            own = ec.w;
        } else {   // G_FORKJOIN
            sprite = open ? k_open : k_join;
            own = 30;
        }
        draw_sprite(v, cell_x(v, gx), cell_y(v, gy), sprite, own, ec);
    }
    for (u32 i = 0; i < MAX_REQUESTERS; i++) {
        const RequesterRec& q = w.req[i];
        if (q.id == 0) continue;
        // D331: the cell its Cancel shuts: a red cross, and while it asks the cell blinks
        if (q.seal && !(q.state & REQ_RESOLVED)) {
            u32 sx = q.seal & 0xFFFFu, sy = q.seal >> 16;
            static const u8 x5[5][4] = { { 3, 3, 5, 5 }, { 7, 3, 9, 5 }, { 5, 5, 7, 7 }, { 3, 7, 5, 9 }, { 7, 7, 9, 9 } };
            bool lit = (q.state & REQ_OPEN) && (w.head.tick / 12u) % 2u == 0;
            bool aim = sim_boss_aim(w, i);              // D345: before a boss only the x blinks, and the cell is green when its wall would hit
            if (aim) add_part(v, cell_x(v, sx), cell_y(v, sy), 0, 0, 12, 12, 29);
            else if (lit && !sim_boss(w)) add_part(v, cell_x(v, sx), cell_y(v, sy), 1, 1, 11, 11, 24);
            for (const u8* p : x5) add_part(v, cell_x(v, sx), cell_y(v, sy), p[0], p[1], p[2], p[3], lit || aim ? ec.w : 24);
        }
        const char* const* sprite = (q.state & REQ_RESOLVED) ? k_open : k_ask;
        draw_sprite(v, cell_x(v, q.x), cell_y(v, q.y), sprite, ec.w, ec);
    }
    // 4. entities: the patrol's nybble, else the block's crate, at its
    // Q16.16 position's corner.
    for (u32 i = 0; i < MAX_ENTITIES; i++) {
        const Entity& e = w.ent[i];
        if (e.kind == E_NONE) continue;
        if (e.kind == E_BOSS && e.phase && (w.head.tick / 6u) % 2u) continue;   // D335: it flickers while it rests
        const char* const* sprite = e.kind == E_PATROL ? k_nybble : e.kind == E_BOSS ? k_boss : k_block;
        u32 cx = (u32)((i64)v.ox + ((i64)e.x * (i64)v.cell >> 16));
        u32 cy = (u32)((i64)v.oy + ((i64)e.y * (i64)v.cell >> 16));
        draw_sprite(v, cx, cy, sprite, 0, ec);
        for (u32 s = 0; e.dir && s < 3; s++) {          // D339: out, with stars over its head
            u32 up = (w.head.tick / 8u + s) % 2u, sx = cx + v.cell / 2 - 8 + s * 6, sy = cy > 6 ? cy - 3 - up * 3 : cy;
            add_rect(v, sx, sy, sx + 3, sy + 3, ec.a);
        }
    }
    // 5. clones (slot order), then Kitty
    for (u32 i = 0; i < MAX_CLONES; i++) {
        const CloneRec& c = w.clone[i];
        if (!c.active) continue;
        float x, y;
        glide_at(gl, 1 + i, c.cur_x, c.cur_y, &x, &y);
        draw_sprite(v, at_px(x, v.ox, v.cell), at_px(y, v.oy, v.cell), k_kitty, 26 + i % 5, ec);
    }
    float kx, ky;
    glide_at(gl, 0, w.player.cell_x, w.player.cell_y, &kx, &ky);
    u32 kpx = at_px(kx, v.ox, v.cell), kpy = at_px(ky, v.oy, v.cell);
    u32 hop = (u32)(hop_height(w) * (float)v.cell * 0.5f + 0.5f);      // D328: a jump is seen
    if (hop) add_part(v, kpx, kpy, 3, 11, 9, 12, ec.dark);             // her shadow stays below
    draw_sprite(v, kpx, kpy > hop ? kpy - hop : 0, k_kitty, ec.a, ec);
    // D281: a join gate that asks for clones shows one mark for each.
    for (u32 g = 0; g < MAX_GATES; g++) {
        const GateRec& gr = w.gate[g];
        if (gr.pos == 0 || (gr.kind != G_FORKJOIN && gr.kind != G_SEMA)) continue;
        // D328: over a semaphore, green for each time it still lets her in, one red when it is shut.
        bool sema = gr.kind == G_SEMA;
        u32 n = sema && !gr.count ? 1u : gr.count;
        u32 here = sema ? gr.count : gr.count ? gate_clones(w, g) : 0;
        u32 x = cell_x(v, gr.pos & 0xFFFFu) + v.cell / 2 - n * 3 + 1;
        u32 y = cell_y(v, gr.pos >> 16) - 6;
        for (u32 i = 0; i < n; i++, x += 6) add_rect(v, x, y, x + 4, y + 4, i < here ? 29 : 24);
    }
    // 6. border, as draw_border: won, else lost, else recording, else frozen.
    u8 pal;
    if (w.player.win) pal = 29;
    else if (w.player.lose) pal = 24;
    else if (recording) pal = 28;
    else if (w.tasks.frozen) pal = 26;
    else return !v.full;
    u32 x1 = v.ox + w_ * v.cell, y1 = v.oy + h_ * v.cell;
    add_rect(v, v.ox - 4, v.oy - 4, x1 + 4, v.oy - 1, pal);
    add_rect(v, v.ox - 4, y1 + 1, x1 + 4, y1 + 4, pal);
    add_rect(v, v.ox - 4, v.oy - 1, v.ox - 1, y1 + 1, pal);
    add_rect(v, x1 + 1, v.oy - 1, x1 + 4, y1 + 1, pal);
    return !v.full;
}
