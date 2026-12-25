#include <cstring>
#include "platform.h"
#include "sim_types.h"

// level/ — the runtime side of the room format (§4.9). It loads a compiled
// RoomBin and validates its checksum; it never parses text (kitty-cc does
// that, tools-side, with line-numbered Guru errors).

// Lay a compiled room into a World: grid memcpy, spawn, goal pad, entities,
// gates, windows, requesters. Deterministic; no allocation.
void lv_world_from_room(World& w, const RoomBin& rb) {
    std::memset(&w, 0, sizeof w);
    std::memcpy(w.grid, rb.grid, GRID_BYTES);
    w.head.room_id = rb.room_id;
    world_seed_rng(w, rb.seed);
    w.head.tick = 0;
    w.pad[0].kind = K_GOAL;
    w.pad[0].x = rb.goal_x;
    w.pad[0].y = rb.goal_y;
    w.pad[1].kind = K_SPAWN;
    w.pad[1].x = rb.spawn_x;
    w.pad[1].y = rb.spawn_y;
    w.player.cell_x = rb.spawn_x;
    w.player.cell_y = rb.spawn_y;
    w.player.prev_cell_x = rb.spawn_x;
    w.player.prev_cell_y = rb.spawn_y;
    for (u32 i = 0; i < rb.ent_count && i < MAX_ENTITIES; i++) {
        const RoomEntityBin& e = rb.ent[i];
        Entity& d = w.ent[i];
        d.id = e.id;
        d.kind = e.kind;
        d.ax = (i32)e.ax << 16;
        d.ay = (i32)e.ay << 16;
        d.bx = (i32)e.bx << 16;
        d.by = (i32)e.by << 16;
        d.phase = e.phase;
        d.period = e.period;
        d.x = d.ax;
        d.y = d.ay;
        d.state = 0;
        if (e.kind == E_BOSS) { d.node = (u32)e.ax | ((u32)e.ay << 16); w.head.flags |= WF_POUNCE; }
    }
    for (u32 i = 0; i < rb.gate_count && i < MAX_GATES; i++) {
        const RoomGateBin& g = rb.gate[i];
        GateRec& d = w.gate[i];
        d.kind = g.kind;
        d.pos = (u32)g.x | ((u32)g.y << 16);
        d.count = g.n;
        d.holders = 0;
        // M3u (D221): a mutex gate that named its pedestal (pad2 == 1) gets
        // the Lock Pedestal in w.pad[2 + i] (slots 2..9, D220); the World
        // then carries WF_LOCKS and the D222 rules run. A linked gate's
        // holders start at 0 (the door is solid until its lock is taken).
        if (g.kind == G_MUTEX && g.pad2 == 1) {
            w.pad[2 + i].x = g.pad0;
            w.pad[2 + i].y = g.pad1;
            w.pad[2 + i].kind = K_PEDESTAL;
            w.pad[2 + i].state = 0;
            w.head.flags |= WF_LOCKS;
        }
        if (g.kind == G_SEMA && g.pad2 == 1) {   // D293: the exit pad of a counting semaphore
            w.pad[2 + i].x = g.pad0;
            w.pad[2 + i].y = g.pad1;
            w.pad[2 + i].kind = K_LEAVE;
        }
        if (g.kind == G_FORKJOIN && g.pad2 == 1) {   // D294: the Fork Pad
            w.pad[2 + i].x = g.pad0;
            w.pad[2 + i].y = g.pad1;
            w.pad[2 + i].kind = K_FORKPAD;
        }
        if (g.kind == G_FORKJOIN && g.pad2 == 2) {   // D300: the keyboard node
            w.pad[2 + i].x = g.pad0;
            w.pad[2 + i].y = g.pad1;
            w.pad[2 + i].kind = K_NODE;
        }
    }
    for (u32 i = 0; i < rb.win_count && i < MAX_WINDOWS; i++) {
        const RoomWindowBin& p = rb.win[i];
        WindowRec& d = w.win[i];
        d.id = p.id;
        d.x = p.x;
        d.y = p.y;
        d.depth = p.depth;
    }
    for (u32 i = 0; i < rb.req_count && i < MAX_REQUESTERS; i++) {
        const RoomRequesterBin& q = rb.req[i];
        RequesterRec& d = w.req[i];
        d.id = q.id;
        d.x = q.x;
        d.y = q.y;
        d.seal = (u32)q.seal_x | ((u32)q.seal_y << 16);
        d.state = 0;
    }
}

void lv_load_room(Levels& lv, const RoomBin* rb, size_t n) {
    std::memset(&lv, 0, sizeof lv);
    if (!rb || n < sizeof(RoomBin)) { lv.loaded = 0; return; }
    if (rb->magic != ROOMBIN_MAGIC || rb->version != ROOMBIN_VERSION ||
        rb->bytes != (u32)n) {
        lv.loaded = 0;
        return;
    }
    u32 crc = crc32c_update(0, (const u8*)rb + 16, n - 16);
    lv.crc_ok = (crc == rb->crc32c) ? 1u : 0u;
    if (!lv.crc_ok) { lv.loaded = 0; return; }
    lv.room = *rb;
    lv.loaded = 1;
}

// M1: Levels holds one compiled room at index 0; the room_id argument selects
// it (M3 grows the table). A room_id that does not match is a no-op.
void lv_replay(Levels& lv, u16 room_id, const InputLog* log) {
    if (!lv.loaded || room_id != lv.room.room_id) return;
    lv_world_from_room(lv.world, lv.room);
    u32 n = log ? log->count : 0;
    for (u32 i = 0; i < n; i++) tick(lv.world, log->lines[i]);
    lv.ticks = lv.world.head.tick;
    HashState h;
    hash_state(lv.world, &h);
    lv.final_hash = h.fnv;
}