/*
 * level.h: loads a level file from assets/levels into memory.
 *
 * A level is a grid of square tiles. World units are tiles, x grows to the right and y grows
 * downwards (row 0 is the top row of the file). The drawing code flips y for the screen.
 *
 * File format (plain text):
 *   name <text>
 *   size <columns> <rows>
 *   tiles            then <rows> lines of <columns> characters:
 *                      .  empty            #  brick           R  rubber (bouncy) block
 *                      E  exit gate (solid until every ring is collected)
 *                      q z p b   brick slopes, solid corner: q top-left, z bottom-right,
 *                                p top-right, b bottom-left
 *                      1 2 3 4   rubber slopes with the same corners as q z p b
 *   water            then <rows> lines of 0/1, 1 where the tile is under water
 *   objects          then one object per line until "end":
 *     ball <col> <row>                      where the ball starts
 *     ring <v|h> <small|big> <x> <y>        a hoop centred at (x, y), vertical or horizontal
 *     thorn <up|down|left|right> <col> <row>
 *     check <col> <row>                     checkpoint crystal
 *     life <col> <row>                      extra life bubble
 *     inflate <dir> <col> <row>             pump: makes the ball big
 *     deflate <col> <row>                   deflator: makes the ball small again
 *     gravity <col> <row>                   power-up: low gravity for a while
 *     jump <col> <row>                      power-up: higher jumps for a while
 *     spike <c0> <r0> <c1> <r1>             a spiked star that patrols that block of tiles
 */
#pragma once
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <vector>
#include <string>

enum ObjKind { OBJ_RING, OBJ_THORN, OBJ_CHECK, OBJ_LIFE, OBJ_INFLATE, OBJ_DEFLATE, OBJ_GRAVITY, OBJ_JUMP };
enum Dir { DIR_UP, DIR_DOWN, DIR_LEFT, DIR_RIGHT };

struct LevelObj {
    int kind;
    int dir;          // thorns and pumps: which way they point; rings: 0 vertical, 1 horizontal
    int big;          // rings: 1 for a big hoop
    double x, y;      // rings: centre; everything else: the tile (col, row)
    int taken;        // collected or used up in this run
};

struct Spike {
    double x0, y0, x1, y1;   // the area its centre may move in
    double x, y, vx, vy, r;
};

struct Level {
    std::string name;
    int w = 0, h = 0;
    std::vector<std::string> tiles;
    std::vector<std::string> water;
    std::vector<LevelObj> objs;
    std::vector<Spike> spikes;
    double startX = 1.5, startY = 1.5;
    int rings = 0;
    // exit gate box in tiles
    int exitX0 = 0, exitY0 = 0, exitX1 = -1, exitY1 = -1;

    char at(int c, int r) const
    {
        if (c < 0 || r < 0 || c >= w || r >= h) return '#';
        return tiles[r][c];
    }
    int wet(int c, int r) const
    {
        if (c < 0 || r < 0 || c >= w || r >= h) return 0;
        return water[r][c] == '1';
    }
};

static int dir_from(const char *s)
{
    if (!strcmp(s, "down")) return DIR_DOWN;
    if (!strcmp(s, "left")) return DIR_LEFT;
    if (!strcmp(s, "right")) return DIR_RIGHT;
    return DIR_UP;
}

/* Reads a level file. Returns 0 if the file is missing or broken. */
int level_load(Level &L, const char *path)
{
    FILE *fp = fopen(path, "r");
    if (!fp) return 0;
    L = Level();
    char line[4096];
    int mode = 0;          // 1 tiles, 2 water, 3 objects
    while (fgets(line, sizeof line, fp)) {
        size_t n = strlen(line);
        while (n && (line[n - 1] == '\n' || line[n - 1] == '\r')) line[--n] = 0;
        if (!strncmp(line, "name ", 5)) { L.name = line + 5; continue; }
        if (!strncmp(line, "size ", 5)) { sscanf(line + 5, "%d %d", &L.w, &L.h); continue; }
        if (!strcmp(line, "tiles")) { mode = 1; continue; }
        if (!strcmp(line, "water")) { mode = 2; continue; }
        if (!strcmp(line, "objects")) { mode = 3; continue; }
        if (!strcmp(line, "end")) break;
        if (mode == 1) {
            std::string s(line);
            s.resize(L.w, '.');
            L.tiles.push_back(s);
        } else if (mode == 2) {
            std::string s(line);
            s.resize(L.w, '0');
            L.water.push_back(s);
        } else if (mode == 3) {
            char k[32] = "", a[32] = "", b[32] = "";
            double x = 0, y = 0, x2 = 0, y2 = 0;
            if (sscanf(line, "%31s", k) != 1) continue;
            LevelObj o = {};
            if (!strcmp(k, "ball")) { sscanf(line, "%*s %lf %lf", &x, &y); L.startX = x + 0.5; L.startY = y + 0.5; continue; }
            if (!strcmp(k, "ring")) {
                sscanf(line, "%*s %31s %31s %lf %lf", a, b, &x, &y);
                o.kind = OBJ_RING; o.dir = a[0] == 'h'; o.big = !strcmp(b, "big"); o.x = x; o.y = y;
                L.objs.push_back(o); L.rings++; continue;
            }
            if (!strcmp(k, "spike")) {
                sscanf(line, "%*s %lf %lf %lf %lf", &x, &y, &x2, &y2);
                Spike s;
                double wdt = x2 - x + 1, hgt = y2 - y + 1;
                double sz = wdt < hgt ? wdt : hgt;
                if (sz > 2) sz = 2;
                s.r = sz * 0.42;
                s.x0 = x + sz / 2; s.x1 = x2 + 1 - sz / 2;
                s.y0 = y + sz / 2; s.y1 = y2 + 1 - sz / 2;
                s.x = s.x0; s.y = s.y0;
                double sp = 2.6;
                s.vx = (s.x1 - s.x0 > 0.01) ? sp : 0;
                s.vy = (s.y1 - s.y0 > 0.01) ? sp : 0;
                L.spikes.push_back(s);
                continue;
            }
            if (!strcmp(k, "thorn") || !strcmp(k, "inflate")) {
                sscanf(line, "%*s %31s %lf %lf", a, &x, &y);
                o.kind = !strcmp(k, "thorn") ? OBJ_THORN : OBJ_INFLATE; o.dir = dir_from(a);
            } else {
                sscanf(line, "%*s %lf %lf", &x, &y);
                if (!strcmp(k, "check")) o.kind = OBJ_CHECK;
                else if (!strcmp(k, "life")) o.kind = OBJ_LIFE;
                else if (!strcmp(k, "deflate")) o.kind = OBJ_DEFLATE;
                else if (!strcmp(k, "gravity")) o.kind = OBJ_GRAVITY;
                else if (!strcmp(k, "jump")) o.kind = OBJ_JUMP;
                else continue;
            }
            o.x = x; o.y = y;
            L.objs.push_back(o);
        }
    }
    fclose(fp);
    while ((int)L.tiles.size() < L.h) L.tiles.push_back(std::string(L.w, '.'));
    while ((int)L.water.size() < L.h) L.water.push_back(std::string(L.w, '0'));
    // exit gate box
    for (int r = 0; r < L.h; r++)
        for (int c = 0; c < L.w; c++)
            if (L.tiles[r][c] == 'E') {
                if (L.exitX1 < 0) { L.exitX0 = L.exitX1 = c; L.exitY0 = L.exitY1 = r; }
                if (c < L.exitX0) L.exitX0 = c;
                if (c > L.exitX1) L.exitX1 = c;
                if (r < L.exitY0) L.exitY0 = r;
                if (r > L.exitY1) L.exitY1 = r;
            }
    return L.w > 0 && L.h > 0;
}
