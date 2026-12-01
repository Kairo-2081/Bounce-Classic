/*
 * art.h: draws a level. Pictures come from assets/images/v2 (made by tools/make_art.py).
 *
 * Every ten levels form a world with its own sky, two layers of scenery that scroll slower than
 * the level (parallax), and its own brick colour.
 */
#pragma once
#include "physics.h"

const int TS = 56;                // tile size in pixels
const int SCREEN_W = 1280, SCREEN_H = 720;
const int WORLD_COUNT = 8;

const char *WORLD_NAMES[WORLD_COUNT] = {
    "Sunrise Meadows", "Golden Canyon", "Moonlit Forest", "Frost Peaks",
    "Coral Lagoon", "Neon Skyline", "Ember Volcano", "Aurora Heights"};

int world_of(int level) { int w = (level - 1) / 10; return w < 0 ? 0 : (w >= WORLD_COUNT ? WORLD_COUNT - 1 : w); }

struct WorldArt { Image sky, far, near_, brick, slope[4]; int loaded; };
WorldArt worldArt[WORLD_COUNT];

struct Art {
    Image rubber, rslope[4], exitClosed, exitOpen;
    Image ball[2], shine[2], mark[2];
    Image ringV[2][2], ringH[2][2];      // [big][done]
    Image thorn[4], pump[4], deflator, check, checkOn, life, powGrav, powJump, spike[2], spikeCore[2];
    Image iconHeart, iconRing, iconStar, iconLock;
    int loaded;
} art;

static void art_img(Image &img, const char *name)
{
    char path[256];
    snprintf(path, sizeof path, "assets/images/v2/%s.png", name);
    if (!iLoadImage(&img, path)) printf("missing picture %s\n", path);
}

void art_load_world(int w)
{
    if (worldArt[w].loaded) return;
    char n[64];
    snprintf(n, sizeof n, "world%d_sky", w + 1); art_img(worldArt[w].sky, n);
    snprintf(n, sizeof n, "world%d_far", w + 1); art_img(worldArt[w].far, n);
    snprintf(n, sizeof n, "world%d_near", w + 1); art_img(worldArt[w].near_, n);
    snprintf(n, sizeof n, "world%d_brick", w + 1); art_img(worldArt[w].brick, n);
    const char *k = "qzpb";
    for (int i = 0; i < 4; i++) { snprintf(n, sizeof n, "world%d_slope_%c", w + 1, k[i]); art_img(worldArt[w].slope[i], n); }
    worldArt[w].loaded = 1;
}

void art_load()
{
    if (art.loaded) return;
    const char *k = "qzpb";
    char n[64];
    art_img(art.rubber, "rubber");
    for (int i = 0; i < 4; i++) { snprintf(n, sizeof n, "rubber_slope_%c", k[i]); art_img(art.rslope[i], n); }
    art_img(art.exitClosed, "exit_closed");
    art_img(art.exitOpen, "exit_open");
    art_img(art.ball[0], "ball_small"); art_img(art.ball[1], "ball_big");
    art_img(art.shine[0], "ball_small_shine"); art_img(art.shine[1], "ball_big_shine");
    art_img(art.mark[0], "ball_small_mark"); art_img(art.mark[1], "ball_big_mark");
    art_img(art.ringV[0][0], "ring_v_small"); art_img(art.ringV[0][1], "ring_v_small_done");
    art_img(art.ringV[1][0], "ring_v_big");   art_img(art.ringV[1][1], "ring_v_big_done");
    art_img(art.ringH[0][0], "ring_h_small"); art_img(art.ringH[0][1], "ring_h_small_done");
    art_img(art.ringH[1][0], "ring_h_big");   art_img(art.ringH[1][1], "ring_h_big_done");
    const char *dn[4] = {"up", "down", "left", "right"};
    for (int i = 0; i < 4; i++) {
        snprintf(n, sizeof n, "thorn_%s", dn[i]); art_img(art.thorn[i], n);
        snprintf(n, sizeof n, "pump_%s", dn[i]); art_img(art.pump[i], n);
    }
    art_img(art.deflator, "deflator");
    art_img(art.check, "check"); art_img(art.checkOn, "check_on");
    art_img(art.life, "life");
    art_img(art.powGrav, "power_gravity"); art_img(art.powJump, "power_jump");
    art_img(art.spike[0], "spike_1"); art_img(art.spike[1], "spike_2");
    art_img(art.spikeCore[0], "spike_1_core"); art_img(art.spikeCore[1], "spike_2_core");
    art_img(art.iconHeart, "icon_heart"); art_img(art.iconRing, "icon_ring");
    art_img(art.iconStar, "icon_star"); art_img(art.iconLock, "icon_lock");
    for (int w = 0; w < WORLD_COUNT; w++) art_load_world(w);
    art.loaded = 1;
}

/* Draws an image centred on (x, y). */
static void art_center(Image &img, double x, double y)
{
    iShowLoadedImage((int)floor(x - img.width / 2.0 + 0.5), (int)floor(y - img.height / 2.0 + 0.5), &img);
}

/* ---- Camera ------------------------------------------------------------------------------- */
struct Camera { double x, y; };   // top-left of the view, in level pixels (y down)

static inline double scr_x(const Camera &c, double wx) { return wx * TS - c.x; }
static inline double scr_y(const Camera &c, double wy) { return SCREEN_H - (wy * TS - c.y); }

void camera_follow(Camera &c, const World &w, double dt, int snap)
{
    double lw = w.L.w * TS, lh = w.L.h * TS;
    double tx = w.b.x * TS - SCREEN_W * 0.5;
    double ty = w.b.y * TS - SCREEN_H * 0.52;
    if (lw <= SCREEN_W) tx = (lw - SCREEN_W) / 2;
    else { if (tx < 0) tx = 0; if (tx > lw - SCREEN_W) tx = lw - SCREEN_W; }
    if (lh <= SCREEN_H - 70) ty = (lh - SCREEN_H) / 2 - 30;
    else { if (ty < -70) ty = -70; if (ty > lh - SCREEN_H) ty = lh - SCREEN_H; }
    if (snap) { c.x = tx; c.y = ty; return; }
    double k = 1 - exp(-dt * 7.0);
    c.x += (tx - c.x) * k;
    c.y += (ty - c.y) * k;
}

/* ---- Background ----------------------------------------------------------------------------- */
void draw_backdrop(int world, double camx, double camy, double t)
{
    WorldArt &a = worldArt[world];
    iShowLoadedImage(0, 0, &a.sky);
    // far and near scenery repeat sideways and drift slowly; the near layer also moves a little up and down
    double fy = -40 - camy * 0.04; if (fy > 0) fy = 0; if (fy < -120) fy = -120;
    double ny = -70 - camy * 0.08; if (ny > 0) ny = 0; if (ny < -180) ny = -180;
    int fo = ((int)floor(camx * 0.12 + t * 4)) % SCREEN_W; if (fo < 0) fo += SCREEN_W;
    iShowLoadedImage(-fo, (int)fy, &a.far);
    iShowLoadedImage(SCREEN_W - fo - 2, (int)fy, &a.far);   // a small overlap hides the seam
    int no = ((int)floor(camx * 0.3)) % SCREEN_W; if (no < 0) no += SCREEN_W;
    iShowLoadedImage(-no, (int)ny, &a.near_);
    iShowLoadedImage(SCREEN_W - no - 2, (int)ny, &a.near_);
}

/* ---- Particles ------------------------------------------------------------------------------ */
struct Particle { double x, y, vx, vy, life, max; int r, g, b; double size; };
const int MAX_PARTICLES = 400;
Particle parts[MAX_PARTICLES];
int partCount = 0;

void fx_burst(double x, double y, int n, int r, int g, int b, double speed, double size)
{
    for (int i = 0; i < n && partCount < MAX_PARTICLES; i++) {
        double a = (rand() % 628) / 100.0, s = speed * (0.4 + (rand() % 60) / 100.0);
        Particle p = {x, y, cos(a) * s, sin(a) * s, 0, 0.5 + (rand() % 50) / 100.0, r, g, b, size};
        parts[partCount++] = p;
    }
}

void fx_update(double dt)
{
    for (int i = 0; i < partCount;) {
        Particle &p = parts[i];
        p.life += dt;
        p.x += p.vx * dt; p.y += p.vy * dt; p.vy += 6 * dt;
        if (p.life >= p.max) parts[i] = parts[--partCount];
        else i++;
    }
}

void fx_draw(const Camera &c)
{
    for (int i = 0; i < partCount; i++) {
        Particle &p = parts[i];
        double a = 1 - p.life / p.max;
        iSetTransparentColor(p.r, p.g, p.b, a);
        iFilledCircle(scr_x(c, p.x), scr_y(c, p.y), p.size * (0.5 + a * 0.5), 10);
    }
}

/* ---- The level ------------------------------------------------------------------------------ */
static int slope_index(char t)
{
    switch (t) { case 'q': case '1': return 0; case 'z': case '2': return 1; case 'p': case '3': return 2; case 'b': case '4': return 3; }
    return -1;
}

void draw_tiles(const World &w, const Camera &c, int world)
{
    WorldArt &a = worldArt[world];
    const Level &L = w.L;
    int open = w.ringsGot >= L.rings;
    int c0 = (int)floor(c.x / TS), c1 = (int)floor((c.x + SCREEN_W) / TS);
    int r0 = (int)floor(c.y / TS), r1 = (int)floor((c.y + SCREEN_H) / TS);
    if (c0 < 0) c0 = 0; if (r0 < 0) r0 = 0;
    if (c1 >= L.w) c1 = L.w - 1; if (r1 >= L.h) r1 = L.h - 1;
    int ox = (int)floor(c.x + 0.5), oy = (int)floor(c.y + 0.5);
    // soft shadow under solid tiles gives the level some depth
    iSetTransparentColor(0, 0, 0, 0.18);
    for (int r = r0; r <= r1; r++)
        for (int col = c0; col <= c1; col++) {
            char t = L.tiles[r][col];
            if (t == '#' || t == 'R')
                iFilledRectangle(col * TS - ox + 6, SCREEN_H - (r * TS - oy) - TS - 6, TS, TS);
        }
    for (int r = r0; r <= r1; r++)
        for (int col = c0; col <= c1; col++) {
            char t = L.tiles[r][col];
            if (t == '.') continue;
            int x = col * TS - ox, y = SCREEN_H - (r * TS - oy) - TS;
            int s = slope_index(t);
            if (t == '#') iShowLoadedImage(x, y, &a.brick);
            else if (t == 'R') iShowLoadedImage(x, y, &art.rubber);
            else if (t == 'E') iShowLoadedImage(x, y, open ? &art.exitOpen : &art.exitClosed);
            else if (s >= 0) iShowLoadedImage(x, y, (t >= '1' && t <= '4') ? &art.rslope[s] : &a.slope[s]);
        }
    // the exit frame
    if (L.exitX1 >= 0) {
        double x0 = scr_x(c, L.exitX0), x1 = scr_x(c, L.exitX1 + 1);
        double y0 = scr_y(c, L.exitY1 + 1), y1 = scr_y(c, L.exitY0);
        if (open) {
            double p = 0.5 + 0.5 * sin(w.time * 5);
            iSetTransparentColor(140, 255, 200, 0.18 + 0.2 * p);
            iFilledRectangle(x0 - 8, y0 - 8, x1 - x0 + 16, y1 - y0 + 16);
        }
        iSetTransparentColor(open ? 120 : 255, open ? 255 : 209, open ? 190 : 102, 1);
        iSetLineWidth(3);
        iRectangle(x0, y0, x1 - x0, y1 - y0);
        iSetLineWidth(1);
    }
}

void draw_water(const World &w, const Camera &c)
{
    const Level &L = w.L;
    int c0 = (int)floor(c.x / TS), c1 = (int)floor((c.x + SCREEN_W) / TS);
    int r0 = (int)floor(c.y / TS), r1 = (int)floor((c.y + SCREEN_H) / TS);
    if (c0 < 0) c0 = 0; if (r0 < 0) r0 = 0;
    if (c1 >= L.w) c1 = L.w - 1; if (r1 >= L.h) r1 = L.h - 1;
    for (int r = r0; r <= r1; r++)
        for (int col = c0; col <= c1; col++) {
            if (!L.wet(col, r)) continue;
            char t = L.tiles[r][col];
            if (t == '#' || t == 'R') continue;
            double x = scr_x(c, col), y = scr_y(c, r + 1);
            iSetTransparentColor(18, 128, 236, 0.52);
            int si = slope_index(t);
            if (si >= 0) {
                // only the open half of a slope tile holds water
                double X0 = x, X1 = x + TS, Y0 = y, Y1 = y + TS;   // screen: Y1 is the top edge
                double px[3], py[3];
                switch (si) {
                case 0: px[0] = X1; py[0] = Y1; px[1] = X1; py[1] = Y0; px[2] = X0; py[2] = Y0; break; // solid top-left
                case 1: px[0] = X0; py[0] = Y1; px[1] = X1; py[1] = Y1; px[2] = X0; py[2] = Y0; break; // solid bottom-right
                case 2: px[0] = X0; py[0] = Y1; px[1] = X0; py[1] = Y0; px[2] = X1; py[2] = Y0; break; // solid top-right
                default: px[0] = X0; py[0] = Y1; px[1] = X1; py[1] = Y1; px[2] = X1; py[2] = Y0; break; // solid bottom-left
                }
                iFilledPolygon(px, py, 3);
                continue;
            }
            int top = !L.wet(col, r - 1) && L.at(col, r - 1) != '#';
            if (top) {
                // a gently moving surface
                double px[12], py[12];
                int n = 0;
                for (int i = 0; i <= 8; i++) {
                    double fx = col + i / 8.0;
                    px[n] = scr_x(c, fx);
                    py[n] = scr_y(c, r) - 6 + 3 * sin(fx * 2.4 + w.time * 2.6);
                    n++;
                }
                px[n] = x + TS; py[n] = y; n++;
                px[n] = x; py[n] = y; n++;
                iFilledPolygon(px, py, n);
                iSetTransparentColor(210, 245, 255, 0.85);
                iSetLineWidth(2);
                for (int i = 0; i < 8; i++) iLine(px[i], py[i], px[i + 1], py[i + 1]);
                iSetLineWidth(1);
            } else {
                iFilledRectangle(x, y, TS, TS);
            }
        }
}

void draw_objects(const World &w, const Camera &c)
{
    for (const LevelObj &o : w.L.objs) {
        double cx, cy;
        if (o.kind == OBJ_RING) { cx = scr_x(c, o.x); cy = scr_y(c, o.y); }
        else { cx = scr_x(c, o.x + 0.5); cy = scr_y(c, o.y + 0.5); }
        if (cx < -120 || cx > SCREEN_W + 120 || cy < -120 || cy > SCREEN_H + 120) continue;
        double bob = sin(w.time * 3 + o.x * 0.7) * 4;
        switch (o.kind) {
        case OBJ_RING:
            if (!o.taken) {
                double p = 0.5 + 0.5 * sin(w.time * 4 + o.x);
                iSetTransparentColor(255, 220, 90, 0.10 + 0.08 * p);
                if (o.dir) iFilledEllipse(cx, cy, (o.big ? 1.5 : 1.0) * TS, 18, 30);
                else iFilledEllipse(cx, cy, 18, (o.big ? 1.5 : 1.0) * TS, 30);
            }
            art_center(o.dir ? art.ringH[o.big][o.taken] : art.ringV[o.big][o.taken], cx, cy);
            break;
        case OBJ_THORN: art_center(art.thorn[o.dir], cx, cy); break;
        case OBJ_INFLATE: art_center(art.pump[o.dir], cx, cy); break;
        case OBJ_DEFLATE: art_center(art.deflator, cx, cy); break;
        case OBJ_CHECK: art_center(o.taken ? art.checkOn : art.check, cx, cy + (o.taken ? 0 : bob * 0.5)); break;
        case OBJ_LIFE: if (!o.taken) art_center(art.life, cx, cy + bob); break;
        case OBJ_GRAVITY: if (!o.taken) art_center(art.powGrav, cx, cy + bob); break;
        case OBJ_JUMP: if (!o.taken) art_center(art.powJump, cx, cy + bob); break;
        }
    }
    for (const Spike &s : w.L.spikes) {
        double cx = scr_x(c, s.x), cy = scr_y(c, s.y);
        if (cx < -120 || cx > SCREEN_W + 120 || cy < -120 || cy > SCREEN_H + 120) continue;
        int k = s.r > 0.6 ? 1 : 0;
        // the spikes spin; the core with its shine stays still so the light looks right
        iRotate(cx, cy, w.time * 120);
        art_center(art.spike[k], cx, cy);
        iUnRotate();
        art_center(art.spikeCore[k], cx, cy);
    }
}

void draw_ball(const World &w, const Camera &c)
{
    const Ball &b = w.b;
    double cx = scr_x(c, b.x), cy = scr_y(c, b.y);
    int k = b.big ? 1 : 0;
    if (w.state == ST_POP || w.state == ST_OVER) {
        double t = w.stateT;
        if (t < 0.25) {
            double s = 1 + t * 2;
            iSetTransparentColor(226, 40, 46, 1 - t * 4);
            iFilledCircle(cx, cy, ball_r(b) * TS * s, 30);
        }
        return;
    }
    if (w.state == ST_WIN) {
        double t = w.stateT;
        if (t > 0.6) return;
        iSetTransparentColor(255, 255, 220, 1 - t / 0.6);
        iFilledCircle(cx, cy, ball_r(b) * TS * (1 - t), 30);
        return;
    }
    // shadow-ish glow when powered up
    if (w.highJumpT > 0 || w.lowGravT > 0) {
        double p = 0.5 + 0.5 * sin(w.time * 10);
        if (w.highJumpT > 0) iSetTransparentColor(40, 210, 255, 0.25 + 0.15 * p);
        else iSetTransparentColor(150, 110, 255, 0.25 + 0.15 * p);
        iFilledCircle(cx, cy, ball_r(b) * TS + 9, 30);
    }
    iRotate(cx, cy, -b.spin);
    art_center(art.ball[k], cx, cy);
    art_center(art.mark[k], cx, cy);
    iUnRotate();
    art_center(art.shine[k], cx, cy);
}

void draw_level(const World &w, const Camera &c, int world)
{
    draw_backdrop(world, c.x, c.y, w.time);
    draw_tiles(w, c, world);
    draw_objects(w, c);
    draw_ball(w, c);
    draw_water(w, c);
    fx_draw(c);
}
