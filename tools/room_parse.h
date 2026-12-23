#pragma once
// Room source text (§8.1): parse + validate with line-numbered Guru errors,
// then compile to the binary room. Host tools only; the runtime never parses.
#include <cstddef>
#include "sim_types.h"

struct RoomSrcEnt { char name[24]; u32 id, kind, x, y, ax, ay, bx, by, phase, period; };
struct RoomSrcGate { char name[24]; u32 id, kind, x, y, n, retry, seal_x, seal_y; };
struct RoomSrcWin { char name[24]; u32 id, x, y, depth; };
struct RoomSrcReq { char name[24]; u32 id, x, y, retry, seal_x, seal_y; };

struct RoomSource {
    char name[64];
    u32 w, h;
    u64 seed;
    u32 par_ticks, par_verbs, par_clones;
    u32 par_line;                 // source line of PAR, for the goal-field bound's Guru line
    u32 spawn_x, spawn_y, goal_x, goal_y;
    u8 grid[GRID_BYTES];
    u32 ent_count; RoomSrcEnt ent[MAX_ENTITIES];
    u32 gate_count; RoomSrcGate gate[MAX_GATES];
    u32 win_count; RoomSrcWin win[MAX_WINDOWS];
    u32 req_count; RoomSrcReq req[MAX_REQUESTERS];
    bool has_win;
};

// Parse + validate. On any schema failure prints the Guru line
// "Software Failure. <file>:<line>: <message>" and returns false [C26].
bool room_parse_file(const char* path, RoomSource* out);

// Compile a validated source (CRC-32C over the content, §4.9).
void room_compile(const RoomSource& src, RoomBin* out, u16 room_id);

// M4e (D249): a chapter — the rooms played in order. CHAPTER name comes
// first and once (the room parser's id rule); then ROOM path, 1 to 32
// times. `;` starts a comment and blank lines are skipped.
constexpr u32 CHAPTER_MAX_ROOMS = 32;
constexpr u32 CHAPTER_PATH_LEN = 96;

struct ChapterDef {
    char name[24];
    u32 count;
    char room[CHAPTER_MAX_ROOMS][CHAPTER_PATH_LEN];
};

// Parse a chapter file. On any schema failure prints the Guru line
// "Software Failure. <file>:<line>: <message>" and returns false, leaving
// *out alone [C26].
bool chapter_parse_file(const char* path, ChapterDef* out);
