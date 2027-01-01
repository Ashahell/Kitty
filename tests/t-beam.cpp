// t-beam.cpp — D367: every level of The Beam can be won, by a search that plays it, and not by doing nothing.
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <unordered_set>
#include <vector>

#include "beam.h"

static int g_fail;
static void check(bool ok, const char* what) { if (!ok) { std::printf("FAIL %s\n", what); g_fail++; } }

struct Node { BeamGame g; i32 from; u8 act; };
struct Seen { i32 from; u8 act; };
static const u32 k_dir[3] = { 0, DIR_W, DIR_E };

static bool missed(const BeamGame& g, const std::vector<i32>& line) {   // too deep to go back for one
    for (size_t i = 0; i < line.size(); i++) if (!(g.shown >> i & 1u) && g.y > (line[i] + 4) * 256) return true;
    return false;
}

// Every `step` ticks one choice: a direction, and FIRE, a jump or neither. The deepest are kept, some of each place.
static bool solve(u32 level, u32 step, bool all, std::vector<u8>* way, u32* ticks) {
    std::vector<Node> now(1), next;
    beam_load(now[0].g, level);
    std::vector<std::vector<Seen>> path;
    std::vector<i32> line;                       // the rows of the list's lines
    for (i32 y = 0; y < now[0].g.rows; y++) for (u32 x = 0; x < BEAM_W; x++) if (now[0].g.map[y][x] == '*') line.push_back(y);
    for (u32 t = 0; t < 4500u / step; t++) {
        next.clear();
        std::unordered_set<u64> seen;
        for (size_t i = 0; i < now.size(); i++) for (u8 a = 0; a < 9; a++) {
            Node n = now[i];
            n.from = (i32)i;
            n.act = a;
            for (u32 k = 0; k < step && !n.g.dead && !n.g.out; k++) beam_tick(n.g, k_dir[a % 3] | (a / 3 == 1 ? (u32)DIR_N : 0u), a / 3 == 2 && k < step - 1, false);
            if (n.g.dead || (all && missed(n.g, line))) continue;
            if (n.g.out) {
                if (all && n.g.got < n.g.count) continue;
                *ticks = n.g.run;
                way->assign(1, a);
                for (i32 at = (i32)i, d = (i32)path.size() - 1; d >= 0; d--) { way->push_back(path[(size_t)d][(size_t)at].act); at = path[(size_t)d][(size_t)at].from; }
                std::reverse(way->begin(), way->end());
                return true;
            }
            const i32 fine = all ? 96 : 32;
            u64 key = (u64)(n.g.x / fine) | (u64)(n.g.y / fine) << 12 | (u64)((n.g.vy + 64) / (all ? 24 : 12)) << 28 | (u64)n.g.colour << 36 | (u64)n.g.shown << 38;
            if (seen.insert(key).second) next.push_back(n);
        }
        if (next.empty()) { i32 deep = 0; for (const Node& n : now) deep = n.g.y > deep ? n.g.y : deep; std::printf("  no way on at row %d\n", deep / 256); return false; }
        const size_t keep = all ? 1600 : 500;
        if (next.size() > keep) {
            auto worth = [all](const Node& n) { return (all ? n.g.got * 4000 + n.g.y / 4 : n.g.y) + (i32)((u32)(n.g.x * 7 + n.g.y * 13) * 2654435761u >> 21); };
            std::nth_element(next.begin(), next.begin() + (long)keep, next.end(), [&](const Node& a, const Node& b) { return worth(a) > worth(b); });
            next.resize(keep);
        }
        path.push_back({});
        for (const Node& n : next) path.back().push_back({ n.from, n.act });
        now.swap(next);
    }
    if (all) { i32 deep = 0; for (const Node& n : now) deep = n.g.y > deep ? n.g.y : deep; std::printf("  out of time at row %d\n", deep / 256); }
    return false;
}

int main(int argc, char** argv) {   // a level's number: only that one
    static BeamGame g;
    static UiQuad q[BEAM_QUADS];
    for (u32 l = 0; l < BEAM_LEVELS; l++) {
        if (argc > 1 && argv[1][0] != (char)('1' + l)) continue;
        for (u32 step : { 6u, 12u }) {
            std::vector<u8> way;
            u32 ticks = 0;
            bool won = solve(l, step, false, &way, &ticks);
            std::printf("level %u, a choice every %u ticks: %s, %u ticks\n", l + 1, step, won ? "won" : "lost", ticks);
            check(won, "a level can be won");
            beam_load(g, l);                     // the same keys again win it again, and every frame fits
            bool fits = true;
            for (u8 a : way) for (u32 k = 0; k < step && !g.out; k++) {
                beam_tick(g, k_dir[a % 3] | (a / 3 == 1 ? (u32)DIR_N : 0u), a / 3 == 2 && k < step - 1, false);
                u32 nr = 0;
                fits = fits && beam_frame(g, q, BEAM_QUADS, &nr) > nr;
            }
            check(g.out && !g.caught && fits, "its keys win it, and all of it can be drawn");
        }
        std::vector<u8> way;
        u32 ticks = 0;
        bool won = solve(l, 6, true, &way, &ticks);
        std::printf("level %u, the whole list: %s, %u ticks\n", l + 1, won ? "found" : "not found", ticks);
        check(won, "the whole list can be found");

        beam_load(g, l);
        beam_tick(g, DIR_E, false, false);
        for (u32 t = 0; t < 3000; t++) beam_tick(g, 0, false, false);
        check(!g.out && g.caught, "who stands still is caught");
        for (u32 every : { 10u, 25u, 40u }) {
            beam_load(g, l);
            u32 at = 0;
            for (u32 t = 0; t < 6000 && !g.out; t++) { beam_tick(g, 0, t % every < 3, false); at = g.caught; }
            check(!g.out || at > 3, "FIRE alone does not win");
        }
    }
    {   // it waits for her; both colours; a block she is in lets her out; R starts again
        beam_load(g, 0);
        i32 beam = g.beam;
        for (u32 t = 0; t < 200; t++) beam_tick(g, 0, false, false);
        check(g.beam == beam && !g.caught, "the beam waits until she moves");
        beam_tick(g, 0, true, false);
        check(g.colour == BC_BLUE && (g.noise >> BN_BLUE & 1u), "FIRE makes blue solid");
        beam_tick(g, 0, true, false);
        check(g.colour == BC_BLUE, "held FIRE changes it once");
        beam_tick(g, 0, false, true);
        check(g.event == BE_AGAIN && g.colour == BC_RED && !g.run, "R starts the level again");
        beam_load(g, 0);
        g.x = 5 * 256; g.y = 15 * 256 + 16; g.colour = BC_BLUE; g.ground = 0;   // in the red floor
        beam_tick(g, 0, true, false);
        i32 y = g.y;
        for (u32 t = 0; t < 12; t++) beam_tick(g, 0, false, false);
        check(g.colour == BC_RED && g.y > y + 200, "a block that turns solid around her lets her fall out");
    }
    std::printf("t-beam %s\n", g_fail ? "FAIL" : "PASS");
    return g_fail ? 1 : 0;
}
