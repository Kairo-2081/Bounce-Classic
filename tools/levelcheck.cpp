/*
 * levelcheck: proves a level can be finished, using the game's own physics.
 *
 * It searches every way of holding left / right / jump (changing input every few frames),
 * starting from the ball's start, and reports whether every ring and the exit can be reached.
 * Moving spikes are ignored (they can always be waited out), power-ups are ignored (they only
 * help), and the exit is treated as open so it can be found.
 *
 *   g++ -O2 -o levelcheck tools/levelcheck.cpp
 *   ./levelcheck assets/levels/level01.txt [more files...]
 */
#include <stdio.h>
#include <stdint.h>
#include <vector>
#include <unordered_set>
#include <deque>
#include "../game/physics.h"

struct Node { Ball b; };

// How finely states are told apart. A path the search finds is always a real one; a coarser grid
// is faster but can miss tight routes. FAST=1 picks the coarse grid.
static double QP = 4.0, QVX = 1.6, QVY = 2.2;

static uint64_t key(const Ball &b)
{
    uint64_t x = (uint64_t)(int64_t)floor(b.x * QP + 4096) & 0xFFFF;
    uint64_t y = (uint64_t)(int64_t)floor(b.y * QP + 4096) & 0xFFFF;
    uint64_t vx = (uint64_t)(int64_t)floor(b.vx / QVX + 64) & 0xFF;
    uint64_t vy = (uint64_t)(int64_t)floor(b.vy / QVY + 64) & 0xFF;
    return x | (y << 16) | (vx << 32) | (vy << 40) | ((uint64_t)b.big << 48) | ((uint64_t)b.grounded << 49);
}

int check(const char *path, int verbose)
{
    World w;
    if (!level_load(w.L, path)) { printf("%s: cannot read\n", path); return 1; }
    w.ignoreSpikes = 1; w.doorAlwaysOpen = 1;
    if (getenv("START")) { sscanf(getenv("START"), "%lf %lf", &w.L.startX, &w.L.startY); }
    world_start(w, 3, 0);
    int nr = 0;
    std::vector<int> ringIdx(w.L.objs.size(), -1);
    for (size_t i = 0; i < w.L.objs.size(); i++) if (w.L.objs[i].kind == OBJ_RING) ringIdx[i] = nr++;
    std::vector<int> got(nr, 0);
    int exitOk = 0;
    std::unordered_set<uint64_t> seen;
    std::deque<Ball> q;
    // let the ball settle first
    Input none = {0, 0, 0};
    game_step(w, none, 20);
    q.push_back(w.b); seen.insert(key(w.b));
    const int MACRO = 7;
    size_t expanded = 0;
    FILE *dump = getenv("DUMP") ? fopen(getenv("DUMP"), "w") : NULL;
    while (!q.empty() && expanded < 12000000) {
        Ball cur = q.front(); q.pop_front(); expanded++;
        if (dump) fprintf(dump, "%.2f %.2f %d\n", cur.x, cur.y, cur.big);
        for (int a = 0; a < 6; a++) {
            Input in = {a % 3 == 1, a % 3 == 2, a >= 3};
            w.b = cur; w.state = ST_PLAY; w.lowGravT = w.highJumpT = 0;
            for (LevelObj &o : w.L.objs) o.taken = 0;
            w.ringsGot = 0;
            int ev = 0, dead = 0;
            for (int f = 0; f < MACRO && !dead; f++) {
                for (int s = 0; s < 2; s++) {
                    int e = step_once(w, in);
                    ev |= e;
                    if (e & EV_POP) { dead = 1; break; }
                }
            }
            if (ev & EV_RING)
                for (size_t i = 0; i < w.L.objs.size(); i++)
                    if (ringIdx[i] >= 0 && w.L.objs[i].taken) got[ringIdx[i]] = 1;
            if (ev & EV_WIN) exitOk = 1;
            if (dead) continue;
            uint64_t k = key(w.b);
            if (seen.insert(k).second) q.push_back(w.b);
        }
    }
    if (dump) fclose(dump);
    int g = 0;
    for (int v : got) g += v;
    int ok = g == nr && exitOk;
    printf("%-34s %s rings %d/%d exit %s  (%zu states)\n", path, ok ? "OK  " : "FAIL", g, nr, exitOk ? "yes" : "NO", expanded);
    if (!ok && verbose) {
        size_t k = 0;
        for (size_t i = 0; i < w.L.objs.size(); i++)
            if (ringIdx[i] >= 0 && !got[ringIdx[i]])
                printf("    missing ring at %.1f %.1f\n", w.L.objs[i].x, w.L.objs[i].y), k++;
    }
    return ok ? 0 : 1;
}

int main(int argc, char **argv)
{
    int bad = 0, verbose = 1;
    if (getenv("FAST")) { QP = 3.0; QVX = 2.2; QVY = 3.0; }
    for (int i = 1; i < argc; i++) bad += check(argv[i], verbose);
    return bad ? 1 : 0;
}
