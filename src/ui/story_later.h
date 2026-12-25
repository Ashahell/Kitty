#pragma once
// story_later.h — D341: the story's pages from the second Core on, for story.cpp only.
#include "story.h"

void story_fill(char* out, const char* s, u32 rooms);        // the text with {rooms} filled in
u32 story_later(const StoryPage& p, u32 era, u32 n, u32 count, u32 rooms, UiQuad* out, u32 cap, u32* nrect);
