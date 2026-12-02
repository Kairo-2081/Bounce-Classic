/*
 * Bounce Classic, version 2.
 *
 * The ball game in the spirit of the classic phone Bounce: 80 levels in eight worlds. Collect
 * every ring to open the exit, use checkpoints, pumps, deflators, rubber and water, and dodge
 * thorns and moving spikes.
 *
 *   game/level.h    reads a level file from assets/levels
 *   game/physics.h  how the ball moves (shared with tools/levelcheck.cpp)
 *   game/art.h      draws a level
 *   game/data.h     progress, the game to continue, the leaderboard and settings in data/
 *   ui.h            menus, panels and buttons
 */
#include <dirent.h>
#include <algorithm>
#include <ctype.h>
#include "iGraphics.h"
#include "iSound.h"
#include "iFont.h"
#include "ui.h"
#include "game/level.h"
#include "game/physics.h"
#include "game/data.h"
#include "game/art.h"

/* ---- State ---------------------------------------------------------------------------------- */
enum Screen { SCR_LOADING, SCR_MENU, SCR_LEVELS, SCR_PLAY, SCR_BOARD, SCR_HELP, SCR_PHONE, SCR_SCORES, SCR_NAME, SCR_DONE };
enum Overlay { OV_NONE, OV_PAUSE, OV_CLEAR, OV_OVER, OV_TUTORIAL };

Screen screen = SCR_LOADING;
int overlay = OV_NONE;
int loadingFrames = 0;

World world;
Camera cam;
int curLevel = 1;
int levelStartScore = 0;      // score when the current level began
int levelPage = 0;            // the world shown on the level screen
double clockMs = 0, accum = 0, uiTime = 0;

// phone (touch) controls
int touch_mode = 0, touch_dir = 0, touch_tutorial_seen = 0, jumpPulse = 0;
const int TOUCH_Y = 92, TOUCH_R = 62, TOUCH_LEFT_X = 110, TOUCH_RIGHT_X = 290, TOUCH_JUMP_X = 1170;

// sound

// name entry after a game
char player_name[40] = "";
int name_index = 0;
int pendingScore = 0, pendingLevel = 0, pendingDone = 0, lastPlace = 0;

// games played since the window opened
struct SessionGame { int score, level, seconds, how; };
const int SESSION_MAX = 8;
SessionGame session[SESSION_MAX];
int sessionCount = 0, sessionTotal = 0;
double gameStartedAt = 0;
enum { END_OVER, END_QUIT, END_DONE };

/* ---- Sound ---------------------------------------------------------------------------------- */
/* Background music. A song (mp3, ogg, wav or flac) put in the music/ folder plays on a loop in
   place of the built-in tune; with several, the first by name is used. The folder is git-ignored,
   so songs added there stay on this computer and are never pushed. The music streams from disk,
   so a long song doesn't slow down starting the game. */
Mix_Music *bgm = NULL;
int bgmStarted = 0;
char bgmName[96] = "";

static int music_file_ok(const char *name)
{
    const char *dot = strrchr(name, '.');
    if (!dot) return 0;
    char ext[8] = "";
    for (int i = 0; i < 7 && dot[i + 1]; i++) ext[i] = (char)tolower((unsigned char)dot[i + 1]);
    return !strcmp(ext, "mp3") || !strcmp(ext, "ogg") || !strcmp(ext, "wav") || !strcmp(ext, "flac");
}

static int music_find(char *path, size_t n)
{
    DIR *d = opendir("music");
    if (!d) return 0;
    char best[256] = "";
    struct dirent *e;
    while ((e = readdir(d)) != NULL)
        if (e->d_name[0] != '.' && music_file_ok(e->d_name) && (!best[0] || strcmp(e->d_name, best) < 0))
            snprintf(best, sizeof best, "%s", e->d_name);
    closedir(d);
    if (!best[0]) return 0;
    snprintf(path, n, "music/%s", best);
    snprintf(bgmName, sizeof bgmName, "%s", best);
    char *dot = strrchr(bgmName, '.');
    if (dot) *dot = 0;
    return 1;
}

void sound_music()
{
    if (!gdata.sound) { if (bgmStarted) Mix_PauseMusic(); return; }
    if (!bgmStarted) {
        char path[300];
        if (music_find(path, sizeof path)) {
            bgm = Mix_LoadMUS(path);
            if (!bgm) { printf("cannot play %s: %s\n", path, Mix_GetError()); bgmName[0] = 0; }
        }
        if (!bgm) bgm = Mix_LoadMUS("assets/sounds/bgmusic.wav");
        if (bgm) {
            Mix_VolumeMusic(MIX_MAX_VOLUME * 60 / 100);
            Mix_PlayMusic(bgm, -1);
            bgmStarted = 1;
        }
    } else {
        Mix_ResumeMusic();
    }
}

void sound_chime()
{
    if (gdata.sound) iPlaySound("assets/sounds/chime.wav", 0, 70);
}

void toggle_sound()
{
    gdata.sound = !gdata.sound;
    data_save_settings();
    sound_music();
}

/* ---- Game flow ------------------------------------------------------------------------------ */
void start_level(int level, int lives, int score)
{
    if (level < 1) level = 1;
    if (level > LEVEL_COUNT) level = LEVEL_COUNT;
    char path[128];
    snprintf(path, sizeof path, "assets/levels/level%02d.txt", level);
    if (!level_load(world.L, path)) { printf("cannot open %s\n", path); screen = SCR_MENU; return; }
    world.ignoreSpikes = 0;
    world.doorAlwaysOpen = 0;
    world_start(world, lives, score);
    curLevel = level;
    levelStartScore = score;
    camera_follow(cam, world, 0, 1);
    partCount = 0;
    overlay = OV_NONE;
    screen = SCR_PLAY;
    touch_dir = 0;
    data_save_game(level, lives, score);
}

void session_record(int how)
{
    if (sessionCount == SESSION_MAX) {
        for (int i = 1; i < SESSION_MAX; i++) session[i - 1] = session[i];
        sessionCount--;
    }
    SessionGame g = {world.score, curLevel, (int)((clockMs - gameStartedAt) / 1000), how};
    session[sessionCount++] = g;
    sessionTotal++;
}

void new_game(int level)
{
    gameStartedAt = clockMs;
    start_level(level, 3, 0);
    sound_music();
}

/* The game ended (out of balls, finished, or quit from the pause card): ask for a name if the
   score makes the top ten. */
void finish_game(int how)
{
    session_record(how);
    data_clear_game();
    pendingScore = world.score;
    pendingLevel = curLevel;
    pendingDone = how == END_DONE;
    overlay = OV_NONE;
    lastPlace = 0;
    if (data_board_qualifies(pendingScore)) {
        name_index = 0; player_name[0] = 0;
        screen = SCR_NAME;
    } else {
        screen = how == END_DONE ? SCR_DONE : SCR_MENU;
    }
}

void level_cleared()
{
    int gained = world.score - levelStartScore;
    if (gained > gdata.best[curLevel]) gdata.best[curLevel] = gained;
    if (curLevel + 1 > gdata.unlocked && curLevel < LEVEL_COUNT) gdata.unlocked = curLevel + 1;
    data_save_progress();
    if (curLevel < LEVEL_COUNT) data_save_game(curLevel + 1, world.lives, world.score);
    overlay = OV_CLEAR;
}

/* ---- Main ----------------------------------------------------------------------------------- */
int main(int argc, char *argv[])
{
    srand((unsigned)time(NULL));
    data_load();
    iInitializeSound();
    iWindowedMode(SCREEN_W, SCREEN_H, "Bounce Classic");
    iStartMainLoop();
    return 0;
}

/* ---- Per-frame update ------------------------------------------------------------------------ */
Input read_input()
{
    Input in = {0, 0, 0};
    in.left = isSpecialKeyPressed(GLUT_KEY_LEFT) || isKeyPressed('a') || isKeyPressed('A');
    in.right = isSpecialKeyPressed(GLUT_KEY_RIGHT) || isKeyPressed('d') || isKeyPressed('D');
    in.jump = isSpecialKeyPressed(GLUT_KEY_UP) || isKeyPressed(' ') || isKeyPressed('w') || isKeyPressed('W');
    if (touch_mode) {
        if (touch_dir < 0) in.left = 1;
        if (touch_dir > 0) in.right = 1;
        if (jumpPulse > 0) in.jump = 1;
    }
    return in;
}

void handle_events(int ev)
{
    double bx = world.b.x, by = world.b.y;
    if (ev & EV_RING) { fx_burst(bx, by, 18, 255, 214, 60, 4.5, 4); sound_chime(); }
    if (ev & EV_OPEN) {
        const Level &L = world.L;
        if (L.exitX1 >= 0) fx_burst((L.exitX0 + L.exitX1 + 1) / 2.0, (L.exitY0 + L.exitY1 + 1) / 2.0, 40, 140, 255, 200, 5, 5);
    }
    if (ev & EV_CHECK) { fx_burst(bx, by, 16, 120, 255, 160, 3.5, 4); sound_chime(); }
    if (ev & EV_LIFE) { fx_burst(bx, by, 20, 255, 90, 120, 4, 4); sound_chime(); }
    if (ev & EV_POWER) { fx_burst(bx, by, 20, 120, 200, 255, 4, 4); sound_chime(); }
    if (ev & EV_BIG) fx_burst(bx, by, 14, 120, 230, 120, 3, 3);
    if (ev & EV_SMALL) fx_burst(bx, by, 14, 255, 140, 60, 3, 3);
    if (ev & EV_SPLASH) fx_burst(bx, by - 0.3, 12, 190, 230, 255, 3, 3);
    if (ev & EV_POP) fx_burst(bx, by, 30, 226, 40, 46, 6, 5);
    if (ev & EV_WIN) { fx_burst(bx, by, 50, 255, 255, 200, 6, 5); sound_chime(); }
}

void update(double dt)
{
    uiTime += dt;
    if (screen != SCR_PLAY) return;
    if (overlay == OV_PAUSE || overlay == OV_TUTORIAL || overlay == OV_OVER || overlay == OV_CLEAR) {
        fx_update(dt);
        return;
    }
    accum += dt;
    if (accum > 0.25) accum = 0.25;
    while (accum >= 1.0 / 60) {
        accum -= 1.0 / 60;
        Input in = read_input();
        if (jumpPulse > 0) jumpPulse--;
        int before = world.state;
        int ev = game_step(world, in, 1);
        handle_events(ev);
        if (world.state == ST_PLAY && before == ST_POP) { camera_follow(cam, world, 0, 1); touch_dir = 0; }
        if (world.state == ST_WIN && world.stateT > 0.9 && overlay == OV_NONE) level_cleared();
        if (world.state == ST_OVER && world.stateT > 0.4 && overlay == OV_NONE) overlay = OV_OVER;
        camera_follow(cam, world, 1.0 / 60, 0);
    }
    fx_update(dt);
}

/* ---- Drawing: in-game bar ------------------------------------------------------------------- */
void draw_hud()
{
    ui_glass(16, 640, 1248, 68, 22, 0.66);
    char buf[64];
    snprintf(buf, sizeof buf, "LEVEL %d", curLevel);
    ui_text_shadow(38, 662, buf, 30, UI_WHITE);
    ui_text(38 + iTextWidth(buf, UI_FONT, 30) + 14, 664, WORLD_NAMES[world_of(curLevel)], 22, UI_MUTED, 1.0, UI_FONT_THIN);

    // rings
    ui_chip(410, 651, 150, 46);
    iShowLoadedImage(418, 654, &art.iconRing);
    snprintf(buf, sizeof buf, "%d / %d", world.ringsGot, world.L.rings);
    ui_text_shadow(462, 661, buf, 28, world.ringsGot >= world.L.rings ? UI_TEAL : UI_WHITE);
    // balls left
    ui_chip(574, 651, 118, 46);
    iShowLoadedImage(582, 654, &art.iconHeart);
    snprintf(buf, sizeof buf, "x %d", world.lives);
    ui_text_shadow(628, 661, buf, 28, world.lives <= 1 ? UI_PINK : UI_WHITE);
    // power-ups
    double x = 712;
    if (world.highJumpT > 0) {
        ui_text(x, 678, "HIGH JUMP", 16, UI_TEAL);
        ui_bar(x, 660, 110, 12, world.highJumpT / PH_POWER_T, UI_TEAL);
        x += 130;
    }
    if (world.lowGravT > 0) {
        ui_text(x, 678, "FLOAT", 16, UI_YELLOW);
        ui_bar(x, 660, 110, 12, world.lowGravT / PH_POWER_T, UI_YELLOW);
    }
    // score
    snprintf(buf, sizeof buf, "%d", world.score);
    int sw = iTextWidth(buf, UI_FONT, 32);
    ui_chip(1108 - sw - 26, 651, sw + 34, 46);
    ui_text_shadow(1108 - sw - 9, 659, buf, 32, UI_YELLOW);
    // sound and pause
    ui_round_button(1160, 676, 23, UI_NAVY_2);
    ui_speaker(1160, 676, gdata.sound, UI_WHITE);
    ui_round_button(1226, 676, 23, UI_PINK);
    ui_pause_glyph(1226, 676, UI_WHITE);

    if (world.ringsGot >= world.L.rings && world.L.rings > 0 && world.state == ST_PLAY) {
        double p = 0.5 + 0.5 * sin(uiTime * 5);
        ui_pill_center(640, 590, "The exit is open!", 24, UI_TEAL, UI_NAVY, 0.7 + 0.25 * p);
    }
}

/* ---- Drawing: touch controls ------------------------------------------------------------------ */
void draw_touch_button(int which, double x, double y, double r, int active)
{
    UiColor face = active ? UI_YELLOW : UI_NAVY_2;
    ui_disc(x, y - 6, r + 8, UI_INK, 0.35, UI_INK, 0.0);
    ui_disc(x, y - 4, r, ui_mix(face, UI_INK, 0.55), active ? 1 : 0.85, ui_mix(face, UI_INK, 0.55), active ? 1 : 0.85);
    ui_disc(x, y, r, ui_mix(face, UI_WHITE, 0.3), active ? 1 : 0.82, ui_mix(face, UI_INK, 0.25), active ? 1 : 0.82, -r * 0.2, r * 0.3);
    ui_color(UI_WHITE, 0.22);
    iFilledEllipse(x, y + r * 0.45, r * 0.6, r * 0.3, 30);
    if (active) ui_color(UI_NAVY); else ui_color(UI_WHITE, 0.95);
    double a = r * 0.42;
    if (which == 0) { double px[] = {x - a, x + a * 0.7, x + a * 0.7}, py[] = {y, y + a, y - a}; iFilledPolygon(px, py, 3); }
    if (which == 1) { double px[] = {x + a, x - a * 0.7, x - a * 0.7}, py[] = {y, y + a, y - a}; iFilledPolygon(px, py, 3); }
    if (which == 2) { double px[] = {x, x - a, x + a}, py[] = {y + a, y - a * 0.7, y - a * 0.7}; iFilledPolygon(px, py, 3); }
}

void draw_touch_controls()
{
    draw_touch_button(0, TOUCH_LEFT_X, TOUCH_Y, TOUCH_R, touch_dir == -1);
    draw_touch_button(1, TOUCH_RIGHT_X, TOUCH_Y, TOUCH_R, touch_dir == 1);
    draw_touch_button(2, TOUCH_JUMP_X, TOUCH_Y, TOUCH_R, jumpPulse > 0);
}

int touch_control_at(int mx, int my)
{
    int xs[] = {TOUCH_LEFT_X, TOUCH_RIGHT_X, TOUCH_JUMP_X};
    for (int i = 0; i < 3; i++) {
        int dx = mx - xs[i], dy = my - TOUCH_Y;
        if (dx * dx + dy * dy <= (TOUCH_R + 12) * (TOUCH_R + 12)) return i + 1;
    }
    return 0;
}

void draw_touch_rows(double left, double top)
{
    draw_touch_button(1, left + 34, top, 30, 1);
    ui_text(left + 90, top - 14, "Forward: keep rolling right, tap again to stop", 30, UI_WHITE);
    draw_touch_button(0, left + 34, top - 85, 30, 0);
    ui_text(left + 90, top - 99, "Back: keep rolling left, tap again to stop", 30, UI_WHITE);
    draw_touch_button(2, left + 34, top - 170, 30, 0);
    ui_text(left + 90, top - 184, "Tap anywhere else to jump (and to swim up in water)", 30, UI_WHITE);
}

/* ---- Drawing: overlays -------------------------------------------------------------------- */
const int BTN_W = 300, BTN_H = 74;

void draw_dim(double a = 0.45) { ui_color(UI_INK, a); iFilledRectangle(0, 0, SCREEN_W, SCREEN_H); }

void draw_pause()
{
    draw_dim();
    ui_card(440, 150, 400, 430, 0.96);
    ui_title_center(640, 500, "Paused", 60);
    ui_button(490, 400, BTN_W, BTN_H, "Resume", UI_PRIMARY);
    ui_button(490, 300, BTN_W, BTN_H, "Restart level", UI_SECONDARY, 34);
    ui_button(490, 200, BTN_W, BTN_H, "Main menu", UI_GHOST, 34);
}

void draw_clear()
{
    draw_dim(0.35);
    ui_card(390, 130, 500, 470, 0.96);
    for (int i = 0; i < 3; i++) {
        double s = 1 + 0.12 * sin(uiTime * 4 + i);
        iShowLoadedImage2((int)(560 + i * 60 - 20 * s), (int)(515 - 20 * s), &art.iconStar, (int)(40 * s), (int)(40 * s));
    }
    char buf[64];
    snprintf(buf, sizeof buf, "Level %d clear!", curLevel);
    ui_title_center(640, 452, buf, 54);
    snprintf(buf, sizeof buf, "+%d points", world.score - levelStartScore);
    ui_text_center(640, 405, buf, 30, UI_YELLOW);
    snprintf(buf, sizeof buf, "Score %d   ·   %d balls left", world.score, world.lives);
    ui_text_center(640, 366, buf, 24, UI_MUTED, 1.0, UI_FONT_THIN);
    if (curLevel < LEVEL_COUNT) {
        ui_button(490, 260, BTN_W, BTN_H, curLevel % 10 == 0 ? "Next world" : "Next level", UI_PRIMARY);
        ui_button(490, 165, BTN_W, BTN_H, "Main menu", UI_GHOST, 34);
    } else {
        ui_button(490, 260, BTN_W, BTN_H, "Finish", UI_PRIMARY);
    }
}

void draw_over()
{
    draw_dim(0.5);
    ui_card(390, 130, 500, 470, 0.96);
    ui_title_center(640, 490, "Out of balls", 56, UI_PINK);
    char buf[64];
    snprintf(buf, sizeof buf, "Final score %d", world.score);
    ui_text_center(640, 440, buf, 32, UI_WHITE);
    snprintf(buf, sizeof buf, "You reached level %d", curLevel);
    ui_text_center(640, 402, buf, 24, UI_MUTED, 1.0, UI_FONT_THIN);
    ui_button(490, 285, BTN_W, BTN_H, "Try again", UI_PRIMARY);
    ui_button(490, 190, BTN_W, BTN_H, data_board_qualifies(world.score) ? "Save my score" : "Main menu", UI_SECONDARY, 34);
}

void draw_touch_tutorial()
{
    draw_dim(0.4);
    ui_card(250, 170, 780, 430, 0.97);
    ui_title_center(640, 535, "Phone controls", 52);
    draw_touch_rows(310, 470);
    ui_text_center(640, 200, "Tap anywhere to play", 30, UI_YELLOW);
}

/* ---- Drawing: menu screens -------------------------------------------------------------------- */
int menuWorld = 0;
double menuScroll = 0;

/* The moving world scenery behind the menus, changing world every few seconds. */
void draw_menu_backdrop()
{
    int w = ((int)(uiTime / 9)) % WORLD_COUNT;
    menuScroll += 1.2;
    draw_backdrop(w, menuScroll * 2, 0, uiTime);
    // a row of the world's bricks along the bottom
    int off = ((int)(menuScroll * 2)) % TS;
    for (int x = -off; x < SCREEN_W; x += TS) iShowLoadedImage(x, 0, &worldArt[w].brick);
    // fade in when the world changes
    double f = fmod(uiTime, 9);
    if (f < 0.6) { ui_color(UI_INK, 1 - f / 0.6); iFilledRectangle(0, 0, SCREEN_W, SCREEN_H); }
    ui_color(UI_INK, 0.25);
    iFilledRectangle(0, 0, SCREEN_W, SCREEN_H);
}

/* A bouncing ball on the menu ground. */
void draw_menu_ball()
{
    double t = fmod(uiTime, 1.1) / 1.1;
    double h = 4 * t * (1 - t);
    double x = 700, y = TS + 25 + h * 170;
    double sq = t < 0.06 || t > 0.94 ? 0.85 : 1.0;
    iScale(x, y - 25, 1 / sq, sq);
    art_center(art.ball[0], x, y);
    art_center(art.shine[0], x, y);
    iUnScale();
}

// menu buttons: x, y, w, h
const int MB_X = 860, MB_W = 330, MB_H = 72;
int menu_has_continue() { return gdata.hasSave; }
int menu_button_y(int i) { return 556 - i * 96; }   // 0 continue/new, 1 new/levels, ...

void draw_menu()
{
    draw_menu_backdrop();
    ui_logo(110, 250);
    draw_menu_ball();
    ui_pill(120, 222, "80 levels  ·  8 worlds", 26, UI_NAVY, UI_YELLOW, 0.75);
    int i = 0;
    char buf[64];
    if (menu_has_continue()) {
        snprintf(buf, sizeof buf, "Continue  ·  Level %d", gdata.saveLevel);
        ui_button(MB_X, menu_button_y(i++), MB_W, MB_H, buf, UI_PRIMARY, 32);
        ui_button(MB_X, menu_button_y(i++), MB_W, MB_H, "New game", UI_SECONDARY);
    } else {
        ui_button(MB_X, menu_button_y(i++), MB_W, MB_H, "New game", UI_PRIMARY);
    }
    ui_button(MB_X, menu_button_y(i++), MB_W, MB_H, "Levels", UI_SECONDARY);
    ui_button(MB_X, menu_button_y(i++), MB_W, MB_H, "Leaderboard", UI_SECONDARY);
    ui_button(MB_X, menu_button_y(i++), MB_W, MB_H, "Help", UI_SECONDARY);
    ui_button(120, 110, 220, 58, "Phone controls", UI_GHOST, 26);
    ui_button(360, 110, 180, 58, "My scores", UI_GHOST, 26);
    ui_button(1150, 16, 110, 50, "Exit", UI_GHOST, 26);
    ui_round_button(1090, 41, 25, UI_NAVY_2);
    ui_speaker(1090, 41, gdata.sound, UI_WHITE);
    if (bgmName[0] && gdata.sound) {
        char np[128];
        snprintf(np, sizeof np, "Now playing: %s", bgmName);
        ui_text_right(1050, 30, np, 20, UI_WHITE, 0.85, UI_FONT_THIN);
    }
    ui_text(120, 182, "Arrow keys or A / D to roll, Up / W / Space to jump, P to pause", 22, UI_MUTED, 1.0, UI_FONT_THIN);
}

// level select layout
const int LV_X0 = 160, LV_Y0 = 284, LV_W = 170, LV_H = 150, LV_GAP = 22;
const int TAB_Y = 520, TAB_W = 128, TAB_H = 52, TAB_X0 = 96;

void level_cell(int i, int *x, int *y) { *x = LV_X0 + (i % 5) * (LV_W + LV_GAP); *y = LV_Y0 - (i / 5) * (LV_H + LV_GAP); }

void draw_levels()
{
    draw_backdrop(levelPage, uiTime * 30, 0, uiTime);
    draw_dim(0.35);
    ui_title(96, 616, "Choose a level", 60);
    char buf[64];
    snprintf(buf, sizeof buf, "%d of %d unlocked", gdata.unlocked, LEVEL_COUNT);
    ui_text_right(1184, 630, buf, 26, UI_YELLOW);
    for (int w = 0; w < WORLD_COUNT; w++) {
        double x = TAB_X0 + w * (TAB_W + 8);
        int open = w * 10 + 1 <= gdata.unlocked;
        int hot = ui_hover(x, TAB_Y, TAB_W, TAB_H) && w != levelPage;
        double lift = ui_box(x, TAB_Y, TAB_W, TAB_H, 16, w == levelPage ? UI_PRIMARY : (open ? UI_GHOST : UI_LOCKED), hot, 4);
        snprintf(buf, sizeof buf, "World %d", w + 1);
        ui_text_center(x + TAB_W / 2, TAB_Y + 16 + lift, buf, 22, open ? UI_WHITE : UI_MUTED);
    }
    ui_title(96, 462, WORLD_NAMES[levelPage], 30);
    for (int i = 0; i < 10; i++) {
        int lv = levelPage * 10 + i + 1, x, y;
        level_cell(i, &x, &y);
        int open = lv <= gdata.unlocked;
        int hot = open && ui_hover(x, y, LV_W, LV_H);
        ui_box(x, y, LV_W, LV_H, 24, open ? UI_SECONDARY : UI_LOCKED, hot, 8);
        snprintf(buf, sizeof buf, "%d", lv);
        if (open) {
            ui_text_center(x + LV_W / 2, y + 58 + (hot ? 3 : 0), buf, 56, UI_NAVY);
            if (gdata.best[lv]) {
                iShowLoadedImage2(x + 14, y + 14 + (hot ? 3 : 0), &art.iconStar, 26, 26);
                snprintf(buf, sizeof buf, "%d", gdata.best[lv]);
                ui_text(x + 46, y + 16 + (hot ? 3 : 0), buf, 20, UI_NAVY);
            } else if (lv <= 11) {
                ui_text_center(x + LV_W / 2, y + 18, "Original", 18, UI_MUTED);
            }
        } else {
            iShowLoadedImage(x + LV_W / 2 - 20, y + LV_H / 2 - 12, &art.iconLock);
            ui_text_center(x + LV_W / 2, y + 18, buf, 22, UI_MUTED);
        }
    }
    ui_button(96, 24, 200, 60, "Back", UI_GHOST, 30);
}

void draw_board()
{
    draw_menu_backdrop();
    ui_title(96, 616, "Leaderboard", 60);
    ui_glass(96, 70, 1088, 520, 26, 0.85);
    if (gdata.boardCount == 0) {
        ui_text_center(640, 330, "No scores yet. Finish a game to set the first one!", 32, UI_MUTED, 1.0, UI_FONT_THIN);
    } else {
        ui_text(150, 540, "#", 24, UI_MUTED);
        ui_text(220, 540, "NAME", 24, UI_MUTED);
        ui_text(760, 540, "LEVEL", 24, UI_MUTED);
        ui_text_right(1130, 540, "SCORE", 24, UI_MUTED);
        for (int i = 0; i < gdata.boardCount; i++) {
            double y = 492 - i * 44;
            UiColor c = i == 0 ? UI_YELLOW : (lastPlace == i + 1 ? UI_TEAL : UI_WHITE);
            char buf[32];
            snprintf(buf, sizeof buf, "%d", i + 1);
            ui_text(150, y, buf, 30, c);
            ui_text(220, y, gdata.board[i].name, 30, c);
            snprintf(buf, sizeof buf, "%d", gdata.board[i].level);
            ui_text(760, y, buf, 30, c);
            snprintf(buf, sizeof buf, "%d", gdata.board[i].score);
            ui_text_right(1130, y, buf, 30, c);
        }
    }
    ui_text_center(640, 24, "Click or press C to go back", 24, UI_YELLOW);
}

void help_row(Image &img, double x, double y, const char *title, const char *text)
{
    art_center(img, x + 28, y + 14);
    ui_text(x + 70, y + 14, title, 26, UI_WHITE);
    ui_text(x + 70, y - 12, text, 20, UI_MUTED, 1.0, UI_FONT_THIN);
}

void draw_help()
{
    draw_menu_backdrop();
    ui_title(96, 630, "How to play", 56);
    ui_glass(70, 80, 1140, 520, 26, 0.86);
    ui_text(110, 552, "Roll with Left / Right (or A / D). Jump with Up, W or Space. Hold jump to keep hopping.", 24, UI_WHITE, 1.0, UI_FONT_THIN);
    ui_text(110, 520, "Collect every ring to open the exit, then roll into it. P pauses, R restarts, M mutes.", 24, UI_WHITE, 1.0, UI_FONT_THIN);
    double l = 110, r = 650, y = 450, s = 66;
    help_row(art.iconRing, l, y, "Ring", "Roll or jump through it");
    help_row(art.check, l, y - s, "Checkpoint", "You come back here after a pop");
    help_row(art.life, l, y - 2 * s, "Extra ball", "One more try");
    help_row(art.pump[0], l, y - 3 * s, "Pump", "Makes you big: you float and jump higher");
    help_row(art.deflator, l, y - 4 * s, "Deflator", "Makes you small again");
    help_row(art.thorn[0], r, y, "Thorn", "Pops the ball");
    help_row(art.spike[0], r, y - s, "Moving spike", "Pops the ball, wait for a gap");
    art_center(art.spikeCore[0], r + 28, y - s + 14);
    help_row(art.rubber, r, y - 2 * s, "Rubber", "Bounces you much higher");
    help_row(art.powJump, r, y - 3 * s, "High jump", "Jump higher for a while");
    help_row(art.powGrav, r, y - 4 * s, "Float", "Lower gravity for a while");
    ui_text(110, 104, "In water a small ball sinks (hold jump to swim up) and a big ball floats.", 22, UI_YELLOW, 1.0, UI_FONT_THIN);
    ui_text_center(640, 30, "Click or press C to go back", 24, UI_YELLOW);
}

void draw_phone()
{
    draw_menu_backdrop();
    ui_title(96, 616, "Phone controls", 60);
    ui_glass(80, 110, 1120, 470, 26, 0.86);
    ui_text(120, 520, "Playing on a phone or tablet? Tap the screen during a level and these buttons appear:", 26, UI_WHITE, 1.0, UI_FONT_THIN);
    draw_touch_rows(140, 440);
    ui_text(120, 170, "With a keyboard, the arrow keys still work and the buttons hide.", 24, UI_MUTED, 1.0, UI_FONT_THIN);
    ui_text_center(640, 40, "Tap anywhere to go back", 26, UI_YELLOW);
}

void draw_scores()
{
    draw_menu_backdrop();
    ui_title(96, 616, "My scores", 60);
    ui_text_right(1184, 630, "since this window opened", 24, UI_MUTED, 1.0, UI_FONT_THIN);
    ui_glass(96, 90, 1088, 500, 26, 0.85);
    if (sessionCount == 0) {
        ui_text_center(640, 330, "No games yet. Play one and it shows up here.", 32, UI_MUTED, 1.0, UI_FONT_THIN);
    } else {
        ui_text(150, 540, "GAME", 24, UI_MUTED);
        ui_text(320, 540, "SCORE", 24, UI_MUTED);
        ui_text(560, 540, "LEVEL", 24, UI_MUTED);
        ui_text(760, 540, "TIME", 24, UI_MUTED);
        ui_text(940, 540, "ENDED", 24, UI_MUTED);
        int best = 0;
        for (int i = 0; i < sessionCount; i++) if (session[i].score > session[best].score) best = i;
        for (int i = 0; i < sessionCount; i++) {
            const SessionGame &g = session[sessionCount - 1 - i];
            double y = 490 - i * 48;
            UiColor c = (sessionCount - 1 - i) == best ? UI_YELLOW : UI_WHITE;
            char buf[32];
            snprintf(buf, sizeof buf, "#%d", sessionTotal - i); ui_text(150, y, buf, 30, c);
            snprintf(buf, sizeof buf, "%d", g.score); ui_text(320, y, buf, 30, c);
            snprintf(buf, sizeof buf, "%d", g.level); ui_text(560, y, buf, 30, c);
            snprintf(buf, sizeof buf, "%d:%02d", g.seconds / 60, g.seconds % 60); ui_text(760, y, buf, 30, c);
            ui_text(940, y, g.how == END_OVER ? "out of balls" : g.how == END_DONE ? "all done!" : "quit", 28, c, 1.0, UI_FONT_THIN);
        }
    }
    ui_text_center(640, 40, "Click or press C to go back", 24, UI_YELLOW);
}

/* ---- Name entry ---------------------------------------------------------------------------- */
const char *NAME_ROWS[] = {"QWERTYUIOP", "ASDFGHJKL", "ZXCVBNM"};
const int KEY_W = 78, KEY_H = 46, KEY_GAP = 8, KEY_X0 = 214;
const int KEY_ROW_Y[] = {180, 126, 72, 18};

static int name_key_rect(int r, int i, int *x, int *y, int *w)
{
    *y = KEY_ROW_Y[r];
    *w = KEY_W;
    if (r < 3) {
        int len = (int)strlen(NAME_ROWS[r]);
        if (i < len) { *x = KEY_X0 + r * 43 + i * (KEY_W + KEY_GAP); return NAME_ROWS[r][i]; }
        if (r == 2 && i == len) { *x = KEY_X0 + r * 43 + len * (KEY_W + KEY_GAP); *w = 2 * KEY_W + KEY_GAP; return '\b'; }
        return 0;
    }
    if (i == 0) { *x = KEY_X0 + 129; *w = 4 * KEY_W + 3 * KEY_GAP; return ' '; }
    if (i == 1) { *x = KEY_X0 + 129 + 4 * (KEY_W + KEY_GAP); *w = 3 * KEY_W + 2 * KEY_GAP; return '\r'; }
    return 0;
}

int name_key_at(int mx, int my)
{
    for (int r = 0; r < 4; r++)
        for (int i = 0; i < 11; i++) {
            int x, y, w, k = name_key_rect(r, i, &x, &y, &w);
            if (k && mx >= x && mx <= x + w && my >= y && my <= y + KEY_H) {
                if (k >= 'A' && k <= 'Z' && name_index > 0) k = k - 'A' + 'a';
                return k;
            }
        }
    return 0;
}

void name_type(int key)
{
    if (key == '\r') {
        if (name_index == 0) return;
        lastPlace = data_board_add(player_name, pendingScore, pendingLevel);
        screen = pendingDone ? SCR_DONE : SCR_BOARD;
        return;
    }
    if (key == '\b') { if (name_index > 0) player_name[--name_index] = 0; return; }
    if (name_index < 20 && ((key >= 'a' && key <= 'z') || (key >= 'A' && key <= 'Z') || (key >= '0' && key <= '9') || key == ' ')) {
        player_name[name_index++] = (char)key;
        player_name[name_index] = 0;
    }
}

void draw_name()
{
    draw_menu_backdrop();
    ui_title_center(640, 640, "New high score!", 54, UI_YELLOW);
    char sc[40];
    snprintf(sc, sizeof sc, "%d points  ·  level %d", pendingScore, pendingLevel);
    ui_text_center(640, 596, sc, 30, UI_WHITE);
    ui_shadow(240, 300, 800, 110, 24, 16, 0.4, -6);
    ui_rrect_grad(240, 300, 800, 110, 24, {232, 238, 252}, 1, UI_WHITE, 1);
    ui_rim(240.5, 300.5, 799, 109, 24, UI_PINK, 0.8, 2.5);
    ui_text(280, 330, name_index ? player_name : "Your name", 64, name_index ? UI_NAVY : UI_MUTED);
    if ((glutGet(GLUT_ELAPSED_TIME) / 500) % 2) {
        ui_color(UI_PINK);
        iFilledRectangle(286 + (name_index ? iTextWidth(player_name, UI_FONT, 64) : 0), 326, 5, 62);
    }
    ui_text_center(640, 258, "Type it, or tap the keys. ENTER or DONE saves.", 22, UI_MUTED, 1.0, UI_FONT_THIN);
    for (int r = 0; r < 4; r++)
        for (int i = 0; i < 11; i++) {
            int x, y, w, k = name_key_rect(r, i, &x, &y, &w);
            if (!k) continue;
            int hot = ui_hover(x, y, w, KEY_H);
            double lift = ui_box(x, y, w, KEY_H, 12, k == '\r' ? UI_PRIMARY : k == '\b' ? UI_GHOST : UI_SECONDARY, hot, 4);
            y += (int)lift;
            UiColor ink = (k == '\r' || k == '\b') ? UI_WHITE : UI_NAVY;
            const char *label = k == '\b' ? "DEL" : k == ' ' ? "SPACE" : k == '\r' ? "DONE" : NULL;
            char one[2] = {(char)k, 0};
            if (!label) label = one;
            ui_text_center(x + w / 2, y + 12, label, 26, ink);
        }
}

void draw_done()
{
    draw_backdrop(WORLD_COUNT - 1, uiTime * 20, 0, uiTime);
    draw_dim(0.3);
    for (int i = 0; i < 7; i++) {
        double a = uiTime * 0.8 + i * 0.9;
        iShowLoadedImage((int)(640 + cos(a) * 380 - 20), (int)(380 + sin(a * 1.3) * 160 - 20), &art.iconStar);
    }
    ui_title_center(640, 470, "You beat all 80 levels!", 64, UI_YELLOW);
    char buf[64];
    snprintf(buf, sizeof buf, "Final score %d", pendingScore);
    ui_text_center(640, 400, buf, 36, UI_WHITE);
    ui_button(490, 220, BTN_W, BTN_H, "Main menu", UI_PRIMARY);
}

/* The pointer, drawn over everything. While a level is running it fades out once the mouse
   has been still for a moment, so it never sits on top of the ball. Hidden on touch screens. */
void draw_cursor(double now)
{
    if (touch_mode) return;
    double alpha = 1.0;
    if (screen == SCR_PLAY && overlay == OV_NONE) {
        double idle = now - ui_mouse_ms;
        alpha = idle < 1500 ? 1.0 : 1.0 - (idle - 1500) / 400.0;
    }
    ui_cursor(alpha);
}

/* Benchmark mode: BOUNCE_BENCH=<seconds> prints the frame rate every 2 s on stderr, then the
   median and lowest sample, and quits. Pair it with BOUNCE_LEVEL and IGRAPHICS_FPS=0 (no cap);
   scripts/bench.sh runs the standard set. Samples start once a level is on screen. */
void bench_frame(double now)
{
    static double limit = -1, start = 0, t0 = 0;
    static int frames = 0, n = 0;
    static double samples[512];
    if (limit < 0) { const char *b = getenv("BOUNCE_BENCH"); limit = b ? atof(b) : 0; }
    if (limit <= 0 || screen != SCR_PLAY) return;
    if (start == 0) { start = t0 = now; return; }
    frames++;
    if (now - t0 >= 2000) {
        double fps = frames * 1000.0 / (now - t0);
        if (n < 512) samples[n++] = fps;
        fprintf(stderr, "bench: %.1f fps\n", fps);
        frames = 0;
        t0 = now;
    }
    if (now - start >= limit * 1000 && n > 0) {
        std::sort(samples, samples + n);
        double median = n % 2 ? samples[n / 2] : (samples[n / 2 - 1] + samples[n / 2]) / 2;
        fprintf(stderr, "bench: level %d, %d samples, median %.1f fps, lowest %.1f fps\n", curLevel, n, median, samples[0]);
        exit(0);
    }
}

/* ---- iDraw ----------------------------------------------------------------------------------- */
void iDraw()
{
    double now = glutGet(GLUT_ELAPSED_TIME);
    bench_frame(now);
    double dt = clockMs ? (now - clockMs) / 1000.0 : 1.0 / 60;
    if (dt > 0.1) dt = 0.1;
    clockMs = now;
    static int cursorHidden = 0;
    if (!cursorHidden) { iHideCursor(); cursorHidden = 1; }   // the game draws its own, see draw_cursor()
    ui_hot_any = 0;
    iClear();
    if (screen == SCR_LOADING) {
        ui_backdrop();
        ui_logo(393, 260);
        ui_text_center(640, 160, "Loading...", 40, UI_MUTED);
        if (++loadingFrames > 2) {
            art_load();
            screen = SCR_MENU;
            sound_music();
            const char *start = getenv("BOUNCE_LEVEL");   // for testing: start straight in a level
            if (start) new_game(atoi(start));
        }
        return;
    }
    update(dt);
    switch (screen) {
    case SCR_MENU: draw_menu(); break;
    case SCR_LEVELS: draw_levels(); break;
    case SCR_BOARD: draw_board(); break;
    case SCR_HELP: draw_help(); break;
    case SCR_PHONE: draw_phone(); break;
    case SCR_SCORES: draw_scores(); break;
    case SCR_NAME: draw_name(); break;
    case SCR_DONE: draw_done(); break;
    case SCR_PLAY:
        draw_level(world, cam, world_of(curLevel));
        draw_hud();
        if (touch_mode && overlay == OV_NONE) draw_touch_controls();
        if (overlay == OV_PAUSE) draw_pause();
        else if (overlay == OV_CLEAR) draw_clear();
        else if (overlay == OV_OVER) draw_over();
        else if (overlay == OV_TUTORIAL) draw_touch_tutorial();
        break;
    default: break;
    }
    draw_cursor(now);
}

/* ---- Input ----------------------------------------------------------------------------------- */
void go_menu()
{
    if (screen == SCR_PLAY && overlay == OV_OVER) { session_record(END_OVER); data_clear_game(); }
    else if (screen == SCR_PLAY) session_record(END_QUIT);
    screen = SCR_MENU;
    overlay = OV_NONE;
    touch_dir = 0;
    data_load();
}

void restart_level() { start_level(curLevel, world.lives > 0 ? world.lives : 3, levelStartScore); }

void iKeyPress(unsigned char key)
{
    if (screen == SCR_NAME) { name_type(key == 13 ? '\r' : key == 8 || key == 127 ? '\b' : key); return; }
    if (key == 'm' || key == 'M') { toggle_sound(); return; }
    if (screen == SCR_PLAY) {
        if (key == 'a' || key == 'd' || key == 'w' || key == ' ' || key == 'A' || key == 'D' || key == 'W') { touch_mode = 0; touch_dir = 0; }
        if (key == 'p' || key == 'P' || key == 27) {
            if (overlay == OV_NONE) overlay = OV_PAUSE;
            else if (overlay == OV_PAUSE) overlay = OV_NONE;
            return;
        }
        if ((key == 'r' || key == 'R') && (overlay == OV_NONE || overlay == OV_PAUSE)) { restart_level(); return; }
        if (key == '\r' && overlay == OV_CLEAR) {
            if (curLevel < LEVEL_COUNT) start_level(curLevel + 1, world.lives, world.score);
            else finish_game(END_DONE);
        }
        return;
    }
    if (key == 'c' || key == 'C' || key == 27) {
        if (screen == SCR_BOARD || screen == SCR_HELP || screen == SCR_PHONE || screen == SCR_SCORES || screen == SCR_LEVELS || screen == SCR_DONE)
            go_menu();
    }
}

void iKeyRelease(unsigned char key) {}

void iSpecialKeyPress(unsigned char key)
{
    if (key == GLUT_KEY_END) { iCloseWindow(); return; }
    if (key == GLUT_KEY_HOME) { go_menu(); return; }
    if (screen == SCR_PLAY && (key == GLUT_KEY_LEFT || key == GLUT_KEY_RIGHT || key == GLUT_KEY_UP)) {
        touch_mode = 0; touch_dir = 0;
        if (overlay == OV_TUTORIAL) overlay = OV_NONE;
    }
    if (screen == SCR_LEVELS) {
        if (key == GLUT_KEY_LEFT && levelPage > 0) levelPage--;
        if (key == GLUT_KEY_RIGHT && levelPage < WORLD_COUNT - 1) levelPage++;
    }
}

void iSpecialKeyRelease(unsigned char key) {}

static int in_box(int mx, int my, double x, double y, double w, double h) { return mx >= x && mx <= x + w && my >= y && my <= y + h; }

void click_play(int mx, int my)
{
    if (overlay == OV_TUTORIAL) { overlay = OV_NONE; return; }
    if (overlay == OV_PAUSE) {
        if (in_box(mx, my, 490, 400, BTN_W, BTN_H)) overlay = OV_NONE;
        else if (in_box(mx, my, 490, 300, BTN_W, BTN_H)) restart_level();
        else if (in_box(mx, my, 490, 200, BTN_W, BTN_H)) go_menu();
        return;
    }
    if (overlay == OV_CLEAR) {
        if (in_box(mx, my, 490, 260, BTN_W, BTN_H)) {
            if (curLevel < LEVEL_COUNT) start_level(curLevel + 1, world.lives, world.score);
            else finish_game(END_DONE);
        } else if (curLevel < LEVEL_COUNT && in_box(mx, my, 490, 165, BTN_W, BTN_H)) go_menu();
        return;
    }
    if (overlay == OV_OVER) {
        if (in_box(mx, my, 490, 285, BTN_W, BTN_H)) { session_record(END_OVER); gameStartedAt = clockMs; start_level(curLevel, 3, levelStartScore); }
        else if (in_box(mx, my, 490, 190, BTN_W, BTN_H)) { overlay = OV_NONE; finish_game(END_OVER); }
        return;
    }
    // the bar's buttons
    if ((mx - 1226) * (mx - 1226) + (my - 676) * (my - 676) < 30 * 30) { overlay = OV_PAUSE; return; }
    if ((mx - 1160) * (mx - 1160) + (my - 676) * (my - 676) < 30 * 30) { toggle_sound(); return; }
    // touch play: the first tap shows the buttons (and the tutorial once)
    if (!touch_mode) {
        touch_mode = 1;
        if (!touch_tutorial_seen) { touch_tutorial_seen = 1; overlay = OV_TUTORIAL; }
        return;
    }
    int b = touch_control_at(mx, my);
    if (b == 1) touch_dir = touch_dir == -1 ? 0 : -1;
    else if (b == 2) touch_dir = touch_dir == 1 ? 0 : 1;
    else jumpPulse = 14;
}

void click_menu(int mx, int my)
{
    int i = 0;
    if (menu_has_continue()) {
        if (in_box(mx, my, MB_X, menu_button_y(i), MB_W, MB_H)) { gameStartedAt = clockMs; start_level(gdata.saveLevel, gdata.saveLives, gdata.saveScore); sound_music(); return; }
        i++;
    }
    if (in_box(mx, my, MB_X, menu_button_y(i++), MB_W, MB_H)) { new_game(1); return; }
    if (in_box(mx, my, MB_X, menu_button_y(i++), MB_W, MB_H)) { screen = SCR_LEVELS; levelPage = world_of(gdata.unlocked); return; }
    if (in_box(mx, my, MB_X, menu_button_y(i++), MB_W, MB_H)) { lastPlace = 0; screen = SCR_BOARD; return; }
    if (in_box(mx, my, MB_X, menu_button_y(i++), MB_W, MB_H)) { screen = SCR_HELP; return; }
    if (in_box(mx, my, 120, 110, 220, 58)) { screen = SCR_PHONE; return; }
    if (in_box(mx, my, 360, 110, 180, 58)) { screen = SCR_SCORES; return; }
    if (in_box(mx, my, 1150, 16, 110, 50)) { iCloseWindow(); return; }
    if ((mx - 1090) * (mx - 1090) + (my - 41) * (my - 41) < 28 * 28) { toggle_sound(); return; }
}

void click_levels(int mx, int my)
{
    if (in_box(mx, my, 96, 24, 200, 60)) { go_menu(); return; }
    for (int w = 0; w < WORLD_COUNT; w++)
        if (in_box(mx, my, TAB_X0 + w * (TAB_W + 8), TAB_Y, TAB_W, TAB_H)) { levelPage = w; return; }
    for (int i = 0; i < 10; i++) {
        int x, y, lv = levelPage * 10 + i + 1;
        level_cell(i, &x, &y);
        if (lv <= gdata.unlocked && in_box(mx, my, x, y, LV_W, LV_H)) { new_game(lv); return; }
    }
}

void iMouseClick(int button, int state, int mx, int my)
{
    if (button != GLUT_LEFT_BUTTON || state != GLUT_DOWN) return;
    switch (screen) {
    case SCR_PLAY: click_play(mx, my); break;
    case SCR_MENU: click_menu(mx, my); break;
    case SCR_LEVELS: click_levels(mx, my); break;
    case SCR_NAME: { int k = name_key_at(mx, my); if (k) name_type(k); break; }
    case SCR_DONE: if (in_box(mx, my, 490, 220, BTN_W, BTN_H)) go_menu(); break;
    case SCR_BOARD: case SCR_HELP: case SCR_PHONE: case SCR_SCORES: go_menu(); break;
    default: break;
    }
}

void iMouseMove(int mx, int my)
{
    ui_mouse_x = mx;
    ui_mouse_y = my;
    ui_mouse_ms = glutGet(GLUT_ELAPSED_TIME);
}

void iMouseDrag(int mx, int my)
{
    ui_mouse_x = mx;
    ui_mouse_y = my;
    ui_mouse_ms = glutGet(GLUT_ELAPSED_TIME);
}
