// screens_levels.h — D353: the levels of screens.cpp. A window later in the list is in front of the ones before it.
const Level k_level[SCR_LEVELS] = {
    { "Move a window", { "Stand on a striped bar,", "hold FIRE and push with an arrow" }, 3, false, {
        { 0, 7, 5, 6, 3, { "======", "...*..", "......" } },
        { 0, 1, 4, 6, 5, { "tttttt", "......", "..K...", "......", "......" } },
        { 0, 15, 2, 4, 5, { "tttt", "....", "..X.", "....", "...." } } } },
    { "It all comes along", { "What is in a window moves with it", "Match the openings" }, 4, false, {
        { 0, 5, 2, 5, 9, { "=====", "#.#.#", "#.#.#", "..#.#", "###.#", "#*..#", "###.#", "###..", "#####" } },
        { 0, 0, 1, 5, 3, { "ttttt", "#K...", "#####" } },
        { 0, 0, 5, 4, 4, { "tttt", "#*.#", "#...", "####" } },
        { 0, 15, 9, 4, 4, { "tttt", "#..#", "..X#", "####" } } } },
    { "Front and back", { "The depth gadget is dead.", "FIRE there: she shoves by hand" }, 4, false, {
        { 0, 8, 5, 8, 5, { "tttttttD", "..#..#..", "#.#.....", "#.*.####", "########" } },
        { 0, 6, 3, 8, 5, { "tttttttD", "........", "..######", "..#*....", "..######" } },
        { 0, 1, 3, 5, 5, { "ttttt", ".....", "..K..", ".....", "....." } },
        { 0, 16, 5, 4, 4, { "tttt", "#..#", "..X#", "####" } } } },
    { "Two windows", { "One window can bring you", "to the next" }, 5, false, {
        { 0, 4, 2, 4, 7, { "====", "##.#", "##.#", "#..#", "#.##", "#.##", "#..." } },
        { 0, 10, 9, 6, 2, { "======", "######" } },
        { 0, 0, 1, 4, 3, { "tttt", "#K..", "####" } },
        { 0, 15, 9, 5, 4, { "ttttt", "#####", "#*..#", "....#" } },
        { 0, 0, 7, 4, 4, { "tttt", "#X.#", "#...", "####" } } } },
    { "Slide the screen", { "Its own title bar slides down.", "See what is behind it" }, 4, true, {
        { 0, 2, 3, 5, 4, { "ttttt", "#*..#", "#...#", "#####" } },
        { 0, 12, 5, 6, 5, { "tttttt", "#*...#", "####.#", "#....#", "######" } },
        { 1, 1, 6, 5, 3, { "=====", "..K..", "....." } },
        { 1, 14, 8, 5, 4, { "ttttt", "#..X#", "...##", "#####" } } } },
    { "Under a window", { "A way can go on under a window.", "Look where the light floor stops" }, 3, false, {
        { 0, 2, 6, 14, 4, { "t.tttttttttttt", "#.##......#.*#", "#....####...X#", "##############" } },
        { 0, 1, 2, 6, 4, { "tttttt", "......", "..K...", "......" } },
        { 0, 7, 3, 7, 6, { "Dtttttt", "#######", "#######", "#######", "#######", "#######" } } } },
    { "All together", { "Two screens, and windows", "on both of them" }, 5, true, {
        { 0, 9, 3, 5, 4, { "=====", "#...#", "#.*.#", "##.##" } },
        { 0, 1, 2, 5, 4, { "ttttt", "#*.##", "#....", "#####" } },
        { 1, 1, 6, 5, 4, { "=====", "#.#.#", "#K#..", "#####" } },
        { 1, 11, 7, 7, 4, { "ttttttD", "#X..#..", "###....", "#######" } },
        { 1, 13, 5, 6, 4, { "tttttD", "#*....", "######", "######" } } } },
};

// The shortest ways out, found by a search over every state. One letter is a step: L R U D walks, l r u d moves
// the window or the screen with FIRE, f is FIRE on a depth gadget.
const char* const k_run[SCR_LEVELS] = {
    "RRRRRRRRRUrrRRRU",
    "RRRRRlddDDDLLLLURDRRRUUURRrrrrrrDDDDDLLRRDDRRRR",
    "RRRRURRRRRRUfDLLLLLLDDRRDDRRURRRRUUfDLLLLLLRRRRRRDRRR",
    "RRRRRrrrrrrrrddddDDDlRllRDDDRRRUDLLLUUULLLLLLlllLLLU",
    "UuuuuuUdddddURRDDrrrrrrrrUddUDuuuuuDdddddddDDRRRUR",
    "RRRURfLLLLDDDDDRRRURRRRRDRRRUD",
    "UUuuuuuUddddURDRRDrrrrrrUUuuDDDuDrrrrrrrrdddddLUfDLLLLRRRDDLDLLULL",
};
