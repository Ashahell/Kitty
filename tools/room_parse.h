#pragma once
// Room source text (§8.1): parse + validate with line-numbered Guru errors,
// then compile to the binary room. Host tools only; the runtime never parses.
#include <cstddef>
#include "sim_types.h"

struct RoomSrcEnt { char name[24]; u32 id, kind, x, y, ax, ay, bx, by, phase, period; };
struct RoomSrcGate { char name[24]; u32 id, kind, x, y, n, retry, seal_x, seal_y; };
struct RoomSrcWin { char name[24]; u32 id, x, y, depth; };
struct RoomSrcReq { char name[24]; u32 id, x, y, retry, seal_x, seal_y; };

// M4n (D283): the longest HINT: the line under the picture is 320 pixels, 8 a letter.
constexpr u32 ROOM_HINT_LEN = 37;     // 36 letters and the end

struct RoomSource {
    char name[64];
    char hint[ROOM_HINT_LEN];     // the HINT line, "" without one; not in the RoomBin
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
    bool disk; u32 disk_x, disk_y;   // D314: a floppy lies here; the game's, not in the RoomBin
};

// Parse + validate. On any schema failure prints the Guru line
// "Software Failure. <file>:<line>: <message>" and returns false [C26].
bool room_parse_file(const char* path, RoomSource* out);

// Compile a validated source (CRC-32C over the content, §4.9).
void room_compile(const RoomSource& src, RoomBin* out, u16 room_id);

// M4e (D249): a chapter — the rooms played in order. CHAPTER name comes
// first and once (the room parser's id rule); then ROOM path, 1 to 32
// times. D362: CLICKS n is a level of The Lost Clicks in a room's place (its path reads "clicks:n"), and
// FLAGS n leaves the chapter's first n flags alone (older rooms had them). `;` starts a comment and blank lines are skipped.
constexpr u32 CHAPTER_MAX_ROOMS = 32;
constexpr u32 CHAPTER_PATH_LEN = 96;

struct ChapterDef {
    char name[24];
    u32 count;
    u32 first;                   // D362: the flag of its first room
    char room[CHAPTER_MAX_ROOMS][CHAPTER_PATH_LEN];
};

// Parse a chapter file. On any schema failure prints the Guru line
// "Software Failure. <file>:<line>: <message>" and returns false, leaving
// *out alone [C26].
bool chapter_parse_file(const char* path, ChapterDef* out);

// M4f (D253): which progress flag a room's win sets — for the names ch1 to
// ch5, exactly those, and rooms 0 to 11 the chapter has: (chapter - 1) * 12
// + room. Else -1: the room is played but not remembered; bits 60 to 63
// stay free for the story.
int chapter_bit(const ChapterDef& c, u32 room);

// M4f (D253): the room a chapter resumes at — the first whose flag is not
// set; 0 when a room before that has no flag bit, or when every room is won.
u32 chapter_resume(const ChapterDef& c, u64 flags);

// M4i (D264): how many of the chapter's rooms are won. A chapter is finished when
// that is c.count.
u32 chapter_won(const ChapterDef& c, u64 flags);

// D362: which level of The Lost Clicks a chapter's room is, from 1; 0 for a room.
u32 chapter_clicks(const ChapterDef& c, u32 room);
