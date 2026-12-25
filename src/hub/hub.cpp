// hub.cpp — M3d D136/D137: the resident step and the hub hash. Integer only,
// fixed arrays, no allocation, no globals with constructors, no libm.
#include <cstring>
#include "hub.h"
#include "menu.h"

namespace {

// N, E, S, W in the DIR_* bit order (the step order of the sim's own actors).
const i32 step_dx[4] = { 0, 1, 0, -1 };
const i32 step_dy[4] = { -1, 0, 1, 0 };
const u8  step_bit[4] = { DIR_N, DIR_E, DIR_S, DIR_W };

}  // namespace

bool hub_fields_build(HubFields& f, const HubDef& def, const World& w, u16 rw, u16 rh) {
    // One cached field per place, in place order: the slot IS the place index,
    // so a route stop's place index selects its field directly.
    std::memset(&f.cache, 0, sizeof f.cache);
    f.queue[0] = 0;
    f.rw = rw;
    f.rh = rh;
    if (def.place_count == 0 || def.place_count > HUB_MAX_PLACES) return false;
    for (u32 p = 0; p < def.place_count; p++) {
        u32 goal = def.place[p].x | (def.place[p].y << 16);
        u32 slot = ff_cache_add(f.cache, w, rw, rh, &goal, 1, f.queue);
        if (slot != p) {
            // A refused add never consumes a slot, but a hub whose place could
            // not be cached has no field to walk: leave it empty and refuse.
            std::memset(&f.cache, 0, sizeof f.cache);
            return false;
        }
    }
    return true;
}

static bool def_valid(const HubDef& def, u16 rw, u16 rh) {
    if (def.res_count == 0 || def.res_count > HUB_MAX_RESIDENTS) return false;
    for (u32 i = 0; i < def.res_count; i++) {
        const HubResidentDef& d = def.res[i];
        if (d.x >= rw || d.y >= rh) return false;
        if (d.stops == 0 || d.stops > HUB_MAX_STOPS) return false;
        for (u32 s = 0; s < d.stops; s++) {
            if (d.stop[s].place >= def.place_count) return false;
            if (d.stop[s].dwell == 0 || d.stop[s].dwell > HUB_MAX_DWELL) return false;
        }
    }
    return true;
}

bool hub_init(HubState& h, HubFields& f, const HubDef& def, const World& w, u16 rw, u16 rh) {
    std::memset(&h, 0, sizeof h);
    if (!def_valid(def, rw, rh)) { std::memset(&f.cache, 0, sizeof f.cache); return false; }
    if (!hub_fields_build(f, def, w, rw, rh)) return false;
    h.res_count = def.res_count;
    for (u32 i = 0; i < def.res_count; i++) {
        HubResident& r = h.res[i];
        const HubResidentDef& d = def.res[i];
        r.id = d.id;
        r.x = d.x;
        r.y = d.y;
        r.stop = 0;
        r.timer = 0;
        r.mode = HUB_WALK;
        r.stops = d.stops;
        for (u32 s = 0; s < d.stops; s++) r.route[s] = d.stop[s];
    }
    // Ascending id order: hub_tick's resident order (delta §3.2) and
    // hub_hash's per-resident order. Insertion sort: 16 entries, integer only.
    for (u32 i = 1; i < h.res_count; i++) {
        HubResident v = h.res[i];
        u32 j = i;
        while (j > 0 && h.res[j - 1].id > v.id) { h.res[j] = h.res[j - 1]; j--; }
        h.res[j] = v;
    }
    return true;
}

void hub_tick(HubState& h, const HubFields& hf) {
    h.tick++;
    for (u32 i = 0; i < h.res_count; i++) {
        HubResident& r = h.res[i];
        if (r.stops == 0) { r.mode = HUB_STUCK; continue; }
        if (r.mode == HUB_DWELL) {
            r.timer -= 1;
            if (r.timer == 0) {
                r.stop = (r.stop + 1u) % r.stops;
                r.mode = HUB_WALK;
                r.timer = 0;
            }
            continue;
        }
        if (r.mode == HUB_STUCK) continue;               // nothing: v0 has no rescue
        const HubStop& to = r.route[r.stop < r.stops ? r.stop : 0];
        const FlowField& f = hf.cache.f[to.place < hf.cache.count ? to.place : 0];
        u16 dist = ff_dist(f, r.x, r.y);
        if (dist == 0) {
            r.mode = HUB_DWELL;
            r.timer = to.dwell;
        } else if (dist == FF_UNREACHED) {
            r.mode = HUB_STUCK;
        } else {
            r.timer += 1;
            if (r.timer == TICKS_PER_CELL) {
                // The field only points at a passable in-room neighbour (a
                // lower distance exists by BFS construction), so the bounds
                // check is belt-and-braces, not a behaviour.
                u32 d = ff_dir(f, r.x, r.y);
                for (u32 k = 0; k < 4; k++) {
                    if (d != step_bit[k]) continue;
                    i32 nx = (i32)r.x + step_dx[k];
                    i32 ny = (i32)r.y + step_dy[k];
                    if (nx >= 0 && ny >= 0 && (u32)nx < (u32)hf.rw && (u32)ny < (u32)hf.rh) {
                        r.x = (u32)nx;
                        r.y = (u32)ny;
                    }
                    break;
                }
                r.timer = 0;
            }
        }
    }
}

bool hub_rebuild(HubState& h, HubFields& hf, const World& w) {
    bool ok = ff_cache_rebuild(hf.cache, w, hf.rw, hf.rh, hf.queue);
    for (u32 i = 0; i < h.res_count; i++) {
        if (h.res[i].mode == HUB_STUCK) {
            h.res[i].mode = HUB_WALK;
            h.res[i].timer = 0;
        }
    }
    return ok;
}

u64 hub_hash(const HubState& h) {
    HashState hs;
    hs.fnv = FNV_OFFSET;
    fnv1a_bytes(&hs, &h.tick, sizeof h.tick);
    fnv1a_bytes(&hs, &h.res_count, sizeof h.res_count);
    for (u32 i = 0; i < h.res_count; i++) {
        const HubResident& r = h.res[i];
        fnv1a_bytes(&hs, &r.id, sizeof r.id);
        fnv1a_bytes(&hs, &r.x, sizeof r.x);
        fnv1a_bytes(&hs, &r.y, sizeof r.y);
        fnv1a_bytes(&hs, &r.stop, sizeof r.stop);
        fnv1a_bytes(&hs, &r.timer, sizeof r.timer);
        fnv1a_bytes(&hs, &r.mode, sizeof r.mode);    // one byte value: no padding
    }
    return hs.fnv;
}

// The flat picture: 20 pixels a cell for the plaza, 10 for a village.
struct HubView { u32 cell, ox, oy; };
static HubView hub_view(const HubDef& hd) {
    if (hd.map_w) return { 10, 20, 26 };
    return { 20, 40, 38 };
}

static void hub_rect(UiFrame* out, float x0, float y0, float x1, float y1, u8 pal) {
    if (out->nquad >= UI_QUAD_MAX) return;
    UiQuad& q = out->quads[out->nquad++];
    std::memset(&q, 0, sizeof q);
    q.x0 = x0; q.y0 = y0; q.x1 = x1; q.y1 = y1;
    q.pal = pal;
    out->nrect++;
}

// M4d: build a UI frame for the hub. Places as squares (palette 4), residents
// as dots (palette 7 when walking, palette 13 when dwelling). The hub grid is
// mapped to logical pixels: each cell is CELL x CELL pixels, offset by
// HUB_OFFSET_X/HUB_OFFSET_Y to center the room in the 320x256 grid.
void hub_frame(const HubState* h, const HubDef* hd, UiFrame* out) {
    out->nrect = 0;
    out->nquad = 0;

    const HubView v = hub_view(*hd);
    const u32 CELL = v.cell, OFFSET_X = v.ox, OFFSET_Y = v.oy;

    // M4e (D251): the backdrop and the plaza floor first, so the hub covers
    // the frame the scene drew under it: a backdrop 0,0 to 320,256 in
    // palette 0, then the plaza floor in palette 1 from cell 1,1 to the end
    // of cell 10,7. Both count in nrect and nquad.
    UiQuad* bg = &out->quads[out->nquad++];
    bg->x0 = 0; bg->y0 = 0; bg->x1 = 320; bg->y1 = 256;
    bg->u0 = 0; bg->v0 = 0; bg->u1 = 0; bg->v1 = 0;
    bg->pal = 0; bg->pad[0] = bg->pad[1] = bg->pad[2] = 0;
    out->nrect++;
    for (u32 y = 0; y < hd->map_h; y++) {         // D317: the village's open cells, a rect a run
        for (u32 x = 0, n; x < hd->map_w; x += n + 1) {
            for (n = 0; x + n < hd->map_w && hub_open(hd->map[y][x + n]); n++) {}
            if (n) hub_rect(out, (float)(OFFSET_X + x * CELL), (float)(OFFSET_Y + y * CELL), (float)(OFFSET_X + (x + n) * CELL), (float)(OFFSET_Y + (y + 1) * CELL), 1);
        }
    }
    if (!hd->map_w) {                             // the plaza: from cell 1,1 to the end of cell 10,7
        hub_rect(out, (float)(OFFSET_X + CELL), (float)(OFFSET_Y + CELL), (float)(OFFSET_X + 11 * CELL), (float)(OFFSET_Y + 8 * CELL), 1);
    }

    // Draw places as squares
    for (u32 i = 0; i < hd->place_count; i++) {
        const HubPlace& p = hd->place[i];
        if (out->nquad >= UI_QUAD_MAX) break;
        UiQuad* q = &out->quads[out->nquad++];
        q->x0 = (float)(OFFSET_X + p.x * CELL);
        q->y0 = (float)(OFFSET_Y + p.y * CELL);
        q->x1 = q->x0 + CELL;
        q->y1 = q->y0 + CELL;
        q->u0 = 0; q->v0 = 0; q->u1 = 0; q->v1 = 0;
        q->pal = 4; q->pad[0] = q->pad[1] = q->pad[2] = 0;
        out->nrect++;
    }

    // Draw residents as dots
    for (u32 i = 0; i < h->res_count; i++) {
        const HubResident& r = h->res[i];
        if (out->nquad >= UI_QUAD_MAX) break;
        UiQuad* q = &out->quads[out->nquad++];
        q->x0 = (float)(OFFSET_X + r.x * CELL + CELL * 3 / 10);
        q->y0 = (float)(OFFSET_Y + r.y * CELL + CELL * 3 / 10);
        q->x1 = q->x0 + (float)(CELL * 2 / 5);
        q->y1 = q->y0 + (float)(CELL * 2 / 5);
        q->u0 = 0; q->v0 = 0; q->u1 = 0; q->v1 = 0;
        q->pal = (r.mode == HUB_DWELL) ? 13 : 7; q->pad[0] = q->pad[1] = q->pad[2] = 0;
        out->nrect++;
    }
}

void hub_kitty_init(HubKitty& k, const HubDef& hd, u32 place) {
    k.x = hd.place[place].x;
    k.y = hd.place[place].y;
    k.timer = 0;
    k.dir = 2;   // south, to the player (D292)
}

void hub_kitty_tick(HubKitty& k, const World& w, u32 rw, u32 rh, u8 dirs) {
    if (k.timer) k.timer--;
    if (k.timer) return;
    for (u32 i = 0; i < 4; i++) {
        if (!(dirs & step_bit[i])) continue;
        i32 nx = (i32)k.x + step_dx[i], ny = (i32)k.y + step_dy[i];
        if (nx < 0 || ny < 0 || (u32)nx >= rw || (u32)ny >= rh || sim_wall_at(w, (u32)nx, (u32)ny)) return;
        k.x = (u32)nx;
        k.y = (u32)ny;
        k.dir = i;
        k.timer = TICKS_PER_CELL;
        return;
    }
}

bool hub_at_fred(const HubKitty& k, const HubDef& hd) {
    i32 dx = (i32)k.x - (i32)hd.fred_x, dy = (i32)k.y - (i32)hd.fred_y;
    return hd.fred_x && !k.timer && dx * dx + dy * dy == 1;
}

int hub_kitty_place(const HubKitty& k, const HubDef& hd) {
    if (k.timer) return -1;
    for (u32 i = 0; i < hd.place_count; i++) {
        if (hd.place[i].x == k.x && hd.place[i].y == k.y) return (int)i;
    }
    return -1;
}

void hub_game_frame(const HubState& h, const HubDef& hd, const HubGame& g, UiFrame* out) {
    hub_frame(&h, &hd, out);
    // hub_frame's order: the backdrop, the floor, the places, the residents.
    u32 first = out->nquad - h.res_count - hd.place_count;
    for (u32 i = 0; i < hd.place_count; i++) {
        if (i >= g.count || !g.ch[i].open) out->quads[first + i].pal = 12;
    }
    const HubView v = hub_view(hd);
    float u = (float)v.cell / 20.0f;
    if (hd.fred_x) {
        float fx = (float)(v.ox + hd.fred_x * v.cell), fy = (float)(v.oy + hd.fred_y * v.cell);
        hub_rect(out, fx + 3.0f * u, fy + 3.0f * u, fx + 17.0f * u, fy + 17.0f * u, 14);
    }
    const HubKitty& k = g.kitty;
    float back = (float)(k.timer * v.cell) / (float)TICKS_PER_CELL;
    float x = (float)(v.ox + k.x * v.cell) - (float)step_dx[k.dir] * back;
    float y = (float)(v.oy + k.y * v.cell) - (float)step_dy[k.dir] * back;
    hub_rect(out, x + 3.0f * u, y + 3.0f * u, x + 17.0f * u, y + 17.0f * u, 13);
    hub_rect(out, x + 5.0f * u, y + 5.0f * u, x + 15.0f * u, y + 15.0f * u, 7);
}
