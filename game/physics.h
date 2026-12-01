/*
 * physics.h: how the ball moves, bounces, floats and pops. No drawing in here, so the level
 * checker in tools/ can run exactly the same rules without a window.
 *
 * Units are tiles and seconds, y grows downwards. game_step() advances the world by one frame.
 */
#pragma once
#include <math.h>
#include "level.h"

/* ---- Tuning ------------------------------------------------------------------------------ */
const double PH_DT        = 1.0 / 120.0;  // physics step (two per frame at 60 fps)
const double PH_GRAVITY   = 32.0;
const double PH_R_SMALL   = 0.45;         // ball radius in tiles
const double PH_R_BIG     = 0.78;
const double PH_JUMP      = 18.0;         // about 5 tiles high, like the original
const double PH_JUMP_BIG  = 24.0;         // an inflated ball jumps much higher
const double PH_RUN       = 7.5;          // top rolling speed, reached only after a run-up
const double PH_CRUISE    = 4.2;          // the ball gets to this speed quickly...
const double PH_ACCEL     = 18.0;
const double PH_AIR_ACCEL = 20.0;
const double PH_BUILD     = 4.0;          // ...and above it speeds up slowly, so it stays easy to steer
const double PH_RUBBER    = 1.32;         // jump boost off rubber
const double PH_POST_R    = 0.08;         // ring posts
const double PH_RING_HALF = 1.0;          // a small ring spans two tiles
const double PH_RING_HALF_BIG = 1.5;      // a big ring spans three
const double PH_POWER_T   = 12.0;         // seconds a power-up lasts

enum { EV_RING = 1, EV_CHECK = 2, EV_LIFE = 4, EV_POP = 8, EV_BIG = 16, EV_SMALL = 32,
       EV_POWER = 64, EV_BOUNCE = 128, EV_OPEN = 256, EV_WIN = 512, EV_JUMP = 1024, EV_SPLASH = 2048 };

enum { ST_PLAY, ST_POP, ST_WIN, ST_OVER };

struct Ball {
    double x, y, vx, vy;
    int big;
    int grounded, onRubber, wet;
    double spin;          // drawing only: how far it has rolled
};

struct Input { int left, right, jump; };

struct World {
    Level L;
    Ball b;
    int state;
    double stateT;        // time in the current state
    int lives, score, ringsGot;
    double checkX, checkY; int checkBig;
    double lowGravT, highJumpT;
    double time;
    int ignoreSpikes;     // the level checker turns moving spikes off
    int doorAlwaysOpen;   // the level checker opens the exit from the start
};

static inline double ball_r(const Ball &b) { return b.big ? PH_R_BIG : PH_R_SMALL; }

/* ---- Tile shapes ------------------------------------------------------------------------- */
static int tile_full(char t, int doorOpen)
{
    return t == '#' || t == 'R' || (t == 'E' && !doorOpen);
}
static int tile_rubber(char t) { return t == 'R' || (t >= '1' && t <= '4'); }

/* Corners of the solid triangle for a slope tile, in tile-local coordinates. */
static int slope_tri(char t, double vx[3], double vy[3])
{
    char k = t;
    if (t == '1') k = 'q'; else if (t == '2') k = 'z'; else if (t == '3') k = 'p'; else if (t == '4') k = 'b';
    switch (k) {
    case 'q': vx[0] = 0; vy[0] = 0; vx[1] = 1; vy[1] = 0; vx[2] = 0; vy[2] = 1; return 1;
    case 'z': vx[0] = 1; vy[0] = 0; vx[1] = 1; vy[1] = 1; vx[2] = 0; vy[2] = 1; return 1;
    case 'p': vx[0] = 0; vy[0] = 0; vx[1] = 1; vy[1] = 0; vx[2] = 1; vy[2] = 1; return 1;
    case 'b': vx[0] = 0; vy[0] = 0; vx[1] = 0; vy[1] = 1; vx[2] = 1; vy[2] = 1; return 1;
    }
    return 0;
}

/* Does the tile fill its whole side `side` (0 top, 1 right, 2 bottom, 3 left)? Used to skip
   edges that are glued to a neighbour, so the ball rolls smoothly across tile seams. */
static int covers_side(char t, int side, int doorOpen)
{
    if (tile_full(t, doorOpen)) return 1;
    char k = t;
    if (t == '1') k = 'q'; else if (t == '2') k = 'z'; else if (t == '3') k = 'p'; else if (t == '4') k = 'b';
    switch (k) {
    case 'q': return side == 0 || side == 3;
    case 'z': return side == 1 || side == 2;
    case 'p': return side == 0 || side == 1;
    case 'b': return side == 2 || side == 3;
    }
    return 0;
}

struct Contact { double nx, ny, depth; int rubber; };

/* Ball (px,py,r) against a convex polygon. Edges flagged in `skip` are ignored as surfaces. */
static int poly_contact(double px, double py, double r, const double *vx, const double *vy, int n,
                        const int *skip, Contact &c)
{
    // signed side test (polygon may be either winding; use centroid to orient normals outward)
    double cx = 0, cy = 0;
    for (int i = 0; i < n; i++) { cx += vx[i]; cy += vy[i]; }
    cx /= n; cy /= n;
    double bestS = -1e9, bnx = 0, bny = 0;
    int inside = 1;
    double bestD = 1e9, cpx = 0, cpy = 0;
    for (int i = 0; i < n; i++) {
        int j = (i + 1) % n;
        double ex = vx[j] - vx[i], ey = vy[j] - vy[i];
        double len = sqrt(ex * ex + ey * ey);
        double nx = ey / len, ny = -ex / len;
        if ((vx[i] - cx) * nx + (vy[i] - cy) * ny < 0) { nx = -nx; ny = -ny; }
        double s = (px - vx[i]) * nx + (py - vy[i]) * ny;
        if (s > 0) inside = 0;
        if (!skip[i]) {
            if (s > bestS) { bestS = s; bnx = nx; bny = ny; }
            double t = ((px - vx[i]) * ex + (py - vy[i]) * ey) / (len * len);
            if (t < 0) t = 0; if (t > 1) t = 1;
            double qx = vx[i] + t * ex, qy = vy[i] + t * ey;
            double d = (px - qx) * (px - qx) + (py - qy) * (py - qy);
            if (d < bestD) { bestD = d; cpx = qx; cpy = qy; }
        }
    }
    if (bestD > 1e8) return 0;
    if (inside) {
        if (bestS < -1e8) return 0;
        c.nx = bnx; c.ny = bny; c.depth = r - bestS;
        return 1;
    }
    double d = sqrt(bestD);
    if (d >= r || d < 1e-9) return 0;
    c.nx = (px - cpx) / d; c.ny = (py - cpy) / d; c.depth = r - d;
    return 1;
}

/* The deepest contact between the ball and the level near it. */
static int deepest_contact(const World &w, double px, double py, double r, Contact &best)
{
    const Level &L = w.L;
    int open = w.doorAlwaysOpen || w.ringsGot >= L.rings;
    int found = 0;
    best.depth = 0;
    int c0 = (int)floor(px - r) - 1, c1 = (int)floor(px + r) + 1;
    int r0 = (int)floor(py - r) - 1, r1 = (int)floor(py + r) + 1;
    for (int row = r0; row <= r1; row++)
        for (int col = c0; col <= c1; col++) {
            char t = L.at(col, row);
            double vx[4], vy[4];
            int n = 0, skip[4] = {0, 0, 0, 0};
            if (tile_full(t, open)) {
                vx[0] = col; vy[0] = row; vx[1] = col + 1; vy[1] = row;
                vx[2] = col + 1; vy[2] = row + 1; vx[3] = col; vy[3] = row + 1;
                n = 4;
                // edges: 0 top, 1 right, 2 bottom, 3 left
                skip[0] = covers_side(L.at(col, row - 1), 2, open);
                skip[1] = covers_side(L.at(col + 1, row), 3, open);
                skip[2] = covers_side(L.at(col, row + 1), 0, open);
                skip[3] = covers_side(L.at(col - 1, row), 1, open);
            } else {
                double tx[3], ty[3];
                if (!slope_tri(t, tx, ty)) continue;
                n = 3;
                for (int i = 0; i < 3; i++) { vx[i] = col + tx[i]; vy[i] = row + ty[i]; }
                for (int i = 0; i < 3; i++) {
                    int j = (i + 1) % 3;
                    // an axis-aligned leg lying on a tile side can be glued to a neighbour
                    if (tx[i] == tx[j]) {
                        int side = tx[i] == 0 ? 3 : 1;
                        skip[i] = covers_side(L.at(col + (side == 1 ? 1 : -1), row), side == 1 ? 3 : 1, open);
                    } else if (ty[i] == ty[j]) {
                        int side = ty[i] == 0 ? 0 : 2;
                        skip[i] = covers_side(L.at(col, row + (side == 2 ? 1 : -1)), side == 2 ? 0 : 2, open);
                    }
                }
            }
            Contact c;
            if (poly_contact(px, py, r, vx, vy, n, skip, c) && c.depth > best.depth) {
                c.rubber = tile_rubber(t);
                best = c; found = 1;
            }
        }
    // ring posts
    for (const LevelObj &o : L.objs) {
        if (o.kind != OBJ_RING) continue;
        double half = o.big ? PH_RING_HALF_BIG : PH_RING_HALF;
        for (int s = -1; s <= 1; s += 2) {
            double qx = o.dir ? o.x + s * half : o.x, qy = o.dir ? o.y : o.y + s * half;
            double dx = px - qx, dy = py - qy, d = sqrt(dx * dx + dy * dy);
            double pen = r + PH_POST_R - d;
            if (pen > best.depth && d > 1e-9) {
                best.nx = dx / d; best.ny = dy / d; best.depth = pen; best.rubber = 0; found = 1;
            }
        }
    }
    return found;
}

static int box_hit(double px, double py, double r, double x0, double y0, double x1, double y1)
{
    double cx = px < x0 ? x0 : (px > x1 ? x1 : px);
    double cy = py < y0 ? y0 : (py > y1 ? y1 : py);
    return (px - cx) * (px - cx) + (py - cy) * (py - cy) < r * r;
}

/* The harmful (or useful) box of a thorn or pump standing in tile (c, r). */
static void stick_box(const LevelObj &o, double &x0, double &y0, double &x1, double &y1)
{
    double c = o.x, r = o.y;
    switch (o.dir) {
    case DIR_UP:    x0 = c + 0.32; x1 = c + 0.68; y0 = r + 0.12; y1 = r + 1; break;
    case DIR_DOWN:  x0 = c + 0.32; x1 = c + 0.68; y0 = r;        y1 = r + 0.88; break;
    case DIR_RIGHT: x0 = c;        x1 = c + 0.88; y0 = r + 0.32; y1 = r + 0.68; break;
    default:        x0 = c + 0.12; x1 = c + 1;    y0 = r + 0.32; y1 = r + 0.68; break;
    }
}

int point_wet(const Level &L, double x, double y) { return L.wet((int)floor(x), (int)floor(y)); }

void world_respawn(World &w)
{
    w.b.x = w.checkX; w.b.y = w.checkY; w.b.vx = w.b.vy = 0;
    w.b.big = w.checkBig;
    w.b.grounded = 0;
    w.lowGravT = w.highJumpT = 0;
    w.state = ST_PLAY; w.stateT = 0;
}

void world_start(World &w, int lives, int score)
{
    for (LevelObj &o : w.L.objs) o.taken = 0;
    w.lives = lives; w.score = score; w.ringsGot = 0;
    w.checkX = w.L.startX; w.checkY = w.L.startY; w.checkBig = 0;
    w.time = 0;
    w.b = Ball();
    world_respawn(w);
}

static void step_spikes(World &w, double dt)
{
    for (Spike &s : w.L.spikes) {
        s.x += s.vx * dt; s.y += s.vy * dt;
        if (s.x < s.x0) { s.x = s.x0; s.vx = fabs(s.vx); }
        if (s.x > s.x1) { s.x = s.x1; s.vx = -fabs(s.vx); }
        if (s.y < s.y0) { s.y = s.y0; s.vy = fabs(s.vy); }
        if (s.y > s.y1) { s.y = s.y1; s.vy = -fabs(s.vy); }
    }
}

/* One physics step. Returns the EV_ events that happened, for sounds and effects. */
static int step_once(World &w, const Input &in)
{
    int ev = 0;
    Ball &b = w.b;
    Level &L = w.L;
    double dt = PH_DT;
    double r = ball_r(b);
    int wasWet = b.wet;
    b.wet = point_wet(L, b.x, b.y);
    if (b.wet && !wasWet && fabs(b.vy) > 4) ev |= EV_SPLASH;

    // gravity and buoyancy
    double g = PH_GRAVITY * (w.lowGravT > 0 ? 0.5 : 1.0);
    if (b.wet) {
        if (b.big) b.vy -= g * 0.55 * dt;          // a big ball floats up
        else if (in.jump) b.vy -= g * 0.30 * dt;   // a small ball swims up while jump is held
        else b.vy += g * 0.38 * dt;                // and sinks slowly otherwise
        double drag = exp(-2.2 * dt);
        b.vy *= drag;
        b.vx *= exp(-0.8 * dt);
    } else {
        b.vy += g * dt;
    }
    if (b.vy > 22) b.vy = 22;
    if (b.vy < -24) b.vy = -24;

    // rolling
    int dirIn = (in.right ? 1 : 0) - (in.left ? 1 : 0);
    double acc = b.grounded ? PH_ACCEL : PH_AIR_ACCEL;
    double top = PH_RUN * (b.wet ? 0.8 : 1.0);
    if (dirIn) {
        double along = b.vx * dirIn;              // speed in the direction being pressed
        if (along < 0) along = 0;
        // on the ground: quick up to cruising speed, then a slow build; in the air the old,
        // stronger steering stays so long leaps from short ledges still work
        double a = b.grounded ? (along < PH_CRUISE ? acc : PH_BUILD) : acc;
        if (b.vx * dirIn < 0) a = acc * 1.6;      // turning round is quick
        b.vx += dirIn * a * dt;
        if (b.vx > top) b.vx = top;
        if (b.vx < -top) b.vx = -top;
    } else {
        b.vx *= exp(-(b.grounded ? 5.0 : 0.6) * dt);
        if (fabs(b.vx) < 0.02) b.vx = 0;
    }

    // jumping
    // a ball can jump off the ground, or off the surface when it floats in water
    int atSurface = b.wet && !point_wet(L, b.x, b.y - r * 0.9);
    if (in.jump && (b.grounded || atSurface)) {
        double j = b.big ? PH_JUMP_BIG : PH_JUMP;
        if (w.highJumpT > 0) j *= 1.32;
        if (b.onRubber) j *= PH_RUBBER;
        if (b.wet && !atSurface) j *= 0.72;
        b.vy = -j;
        b.grounded = 0;
        ev |= EV_JUMP;
    }

    // move, then push out of anything solid
    double ox = b.x, oy = b.y;
    b.x += b.vx * dt; b.y += b.vy * dt;
    b.spin += b.vx * dt / (r * 2 * 3.14159265) * 360.0;
    int grounded = 0, rubber = 0;
    for (int it = 0; it < 6; it++) {
        Contact c;
        if (!deepest_contact(w, b.x, b.y, r, c)) break;
        b.x += c.nx * (c.depth + 1e-6); b.y += c.ny * (c.depth + 1e-6);
        double vn = b.vx * c.nx + b.vy * c.ny;
        if (vn < 0) {
            double e = 0;
            if (c.rubber) e = 0.82;
            else if (-vn > 6) e = 0.32;
            if (c.ny > 0.5) e = c.rubber ? 0.5 : 0;   // ceilings don't bounce much
            b.vx -= (1 + e) * vn * c.nx; b.vy -= (1 + e) * vn * c.ny;
            if (-vn > 7) ev |= EV_BOUNCE;
        }
        if (c.ny < -0.5) { grounded = 1; if (c.rubber) rubber = 1; }
    }
    b.grounded = grounded; b.onRubber = rubber;   // holding jump keeps hopping on each landing

    // objects
    int open = w.ringsGot >= L.rings;
    for (LevelObj &o : L.objs) {
        if (o.taken && o.kind != OBJ_THORN && o.kind != OBJ_INFLATE && o.kind != OBJ_DEFLATE) continue;
        double x0, y0, x1, y1;
        switch (o.kind) {
        case OBJ_RING: {
            double half = (o.big ? PH_RING_HALF_BIG : PH_RING_HALF) - PH_POST_R;
            int crossed;
            if (!o.dir) crossed = (ox - o.x) * (b.x - o.x) <= 0 && ox != b.x && fabs(b.y - o.y) < half;
            else        crossed = (oy - o.y) * (b.y - o.y) <= 0 && oy != b.y && fabs(b.x - o.x) < half;
            if (crossed) {
                o.taken = 1; w.ringsGot++; w.score += 500; ev |= EV_RING;
                if (w.ringsGot >= L.rings) ev |= EV_OPEN;
            }
            break;
        }
        case OBJ_THORN:
            stick_box(o, x0, y0, x1, y1);
            if (box_hit(b.x, b.y, r * 0.92, x0, y0, x1, y1)) return ev | EV_POP;
            break;
        case OBJ_INFLATE:
            stick_box(o, x0, y0, x1, y1);
            if (!b.big && box_hit(b.x, b.y, r, x0, y0, x1, y1)) {
                b.big = 1; ev |= EV_BIG;
                // grow away from the pump so the ball doesn't start inside a wall
                Contact c;
                for (int it = 0; it < 8 && deepest_contact(w, b.x, b.y, PH_R_BIG, c); it++) {
                    b.x += c.nx * (c.depth + 1e-6); b.y += c.ny * (c.depth + 1e-6);
                }
            }
            break;
        case OBJ_DEFLATE:
            if (b.big && box_hit(b.x, b.y, r, o.x + 0.05, o.y + 0.05, o.x + 0.95, o.y + 0.95)) { b.big = 0; ev |= EV_SMALL; }
            break;
        case OBJ_CHECK:
            if (box_hit(b.x, b.y, r, o.x + 0.2, o.y + 0.1, o.x + 0.8, o.y + 0.9)) {
                o.taken = 1; w.checkX = o.x + 0.5; w.checkY = o.y + 0.5; w.checkBig = b.big;
                w.score += 500; ev |= EV_CHECK;
            }
            break;
        case OBJ_LIFE:
            if (box_hit(b.x, b.y, r, o.x + 0.15, o.y + 0.15, o.x + 0.85, o.y + 0.85)) {
                o.taken = 1; w.lives++; w.score += 1000; ev |= EV_LIFE;
            }
            break;
        case OBJ_GRAVITY:
        case OBJ_JUMP:
            if (box_hit(b.x, b.y, r, o.x + 0.15, o.y + 0.15, o.x + 0.85, o.y + 0.85)) {
                o.taken = 1; ev |= EV_POWER; w.score += 250;
                if (o.kind == OBJ_GRAVITY) w.lowGravT = PH_POWER_T; else w.highJumpT = PH_POWER_T;
            }
            break;
        }
    }

    if (!w.ignoreSpikes)
        for (const Spike &s : L.spikes) {
            double dx = b.x - s.x, dy = b.y - s.y, rr = r + s.r * 0.82;
            if (dx * dx + dy * dy < rr * rr) return ev | EV_POP;
        }

    // the exit
    if ((open || w.doorAlwaysOpen) && L.exitX1 >= 0 &&
        box_hit(b.x, b.y, r, L.exitX0 + 0.2, L.exitY0 + 0.2, L.exitX1 + 0.8, L.exitY1 + 0.8))
        ev |= EV_WIN;

    // fell out of the map
    if (b.y > L.h + 3 || b.y < -6 || b.x < -3 || b.x > L.w + 3) ev |= EV_POP;
    return ev;
}

/* Advances the world by `frames` frames of 1/60 s. */
int game_step(World &w, const Input &in, int frames = 1)
{
    int ev = 0;
    for (int f = 0; f < frames; f++)
        for (int s = 0; s < 2; s++) {
            w.time += PH_DT;
            w.stateT += PH_DT;
            if (w.lowGravT > 0) w.lowGravT -= PH_DT;
            if (w.highJumpT > 0) w.highJumpT -= PH_DT;
            step_spikes(w, PH_DT);
            if (w.state == ST_PLAY) {
                int e = step_once(w, in);
                ev |= e;
                if (e & EV_POP) { w.state = ST_POP; w.stateT = 0; }
                else if (e & EV_WIN) { w.state = ST_WIN; w.stateT = 0; w.score += 5000; }
            } else if (w.state == ST_POP && w.stateT > 1.1) {
                w.lives--;                                 // lives counts balls left, this one included
                if (w.lives <= 0) { w.lives = 0; w.state = ST_OVER; w.stateT = 0; }
                else world_respawn(w);
            }
        }
    return ev;
}
