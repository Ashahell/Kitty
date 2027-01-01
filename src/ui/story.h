#pragma once
// story.h — D311, D341: the story's pages, read from data/story/*.story (its head says how a page is
// written), and how they are drawn. Pure: no platform, no render, no allocation.
#include "menu.h"

constexpr u32 STORY_CORES = 5;
constexpr u32 STORY_PAGES = 64, STORY_LINES = 9, STORY_TEXT = 40;
enum StoryPart : u8 { PART_OPENING = 0, PART_CORE = 1, PART_FREE = 6, PART_FRED = 10, PART_DISK1, PART_DISK2, PART_DISK3, PART_BOSS1, PART_BOSS2, PART_README, PART_PUSH, PART_MOVES, PART_COUNT };   // PART_CORE + c, PART_FREE + c
enum StoryPicture : u8 { PIC_NONE = 0, PIC_MODULES, PIC_FROZEN, PIC_CORE, PIC_FREE, PIC_KATHY, PIC_FRED, PIC_NOTE, PIC_COUNT };

struct StoryPage {
    u8 part, picture, lines, pad;
    char title[STORY_TEXT];
    char text[STORY_LINES][STORY_TEXT];
};
struct Story { StoryPage page[STORY_PAGES]; u32 count; };

// The names of the five Cores and their modules, for the hub's doors too.
struct StoryCore { const char* name; const char* module; };
extern const StoryCore STORY_CORE[STORY_CORES];

// 0 when the file is good: every part has a page. Else the line that is wrong (the last + 1 for a
// part without a page), and s holds no pages.
u32 story_parse(Story& s, const char* data, size_t n);
u32 story_count(const Story& s, u32 part);
const StoryPage* story_page(const Story& s, u32 part, u32 n);   // the part's page n, or 0

// The page's quads, rects first: the return is how many, *nrect how many of them are rects. 0 when they
// do not fit. n of count is the page's place in its part. With kathy and fred their picture is under it.
// D340, D341: the page is a README of its time, and the times go on with the Cores: 1 a text viewer of the 1980s,
// 2 Workbench 2's help window, 3 a page in a web browser of the 1990s, 4 a sheet in a document viewer, 5 a dark
// page of today. story_era: a part's time; look is the game's look (1..4), for the parts that belong to no Core.
constexpr u32 STORY_QUADS = 800, STORY_ERAS = 5;
extern const u8 STORY_COLOUR[STORY_ERAS][16][3];
u32 story_era(u32 part, u32 look);
u32 story_frame(const StoryPage& p, u32 era, u32 n, u32 count, u32 rooms, UiQuad* out, u32 cap, u32* nrect);
