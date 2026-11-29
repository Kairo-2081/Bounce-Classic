/*
 * ui.h: Bounce Classic's look. A modern flat style: a deep navy base, a bold palette of pink,
 * yellow and teal, rounded shapes, Antonio for text, and the original chalk logo.
 *
 * Everything is drawn with plain OpenGL shapes, so it costs almost nothing per frame (no large
 * images to draw every frame), which also keeps the game smooth when it is streamed.
 * Level pieces are drawn exactly on the collision boxes the game uses, so what you see is what
 * you hit.
 */
#pragma once

struct UiColor { int r, g, b; };

const UiColor UI_NAVY   = {20, 33, 61};
const UiColor UI_NAVY_2 = {31, 48, 87};
const UiColor UI_INK    = {14, 22, 43};
const UiColor UI_WHITE  = {255, 255, 255};
const UiColor UI_MUTED  = {168, 180, 214};
const UiColor UI_PINK   = {239, 71, 111};
const UiColor UI_YELLOW = {255, 209, 102};
const UiColor UI_TEAL   = {6, 214, 160};

const char *UI_FONT      = "assets/fonts/Antonio-Bold.ttf";
const char *UI_FONT_THIN = "assets/fonts/Antonio.ttf";

int ui_mouse_x = -1, ui_mouse_y = -1;   // kept up to date by iMouseMove, for hover effects

void ui_color(UiColor c, double a = 1.0) { iSetTransparentColor(c.r, c.g, c.b, a); }

/* A rounded rectangle as one convex polygon, so translucent fills have no overlapping seams. */
void ui_rrect(double x, double y, double w, double h, double r)
{
    if (r > w / 2) r = w / 2;
    if (r > h / 2) r = h / 2;
    const int seg = 8;
    double px[4 * (seg + 1)], py[4 * (seg + 1)];
    double cx[4] = {x + w - r, x + r, x + r, x + w - r};
    double cy[4] = {y + h - r, y + h - r, y + r, y + r};
    int n = 0;
    for (int c = 0; c < 4; c++)
        for (int i = 0; i <= seg; i++)
        {
            double a = (c * 90 + i * 90.0 / seg) * 3.14159265 / 180;
            px[n] = cx[c] + r * cos(a);
            py[n] = cy[c] + r * sin(a);
            n++;
        }
    iFilledPolygon(px, py, n);
}

int ui_hover(double x, double y, double w, double h)
{
    return ui_mouse_x >= x && ui_mouse_x <= x + w && ui_mouse_y >= y && ui_mouse_y <= y + h;
}

void ui_text(double x, double y, const char *text, int size, UiColor c, double a = 1.0, const char *font = UI_FONT)
{
    ui_color(c, a);
    iShowText(x, y, text, font, size);
}

void ui_text_center(double cx, double y, const char *text, int size, UiColor c, double a = 1.0, const char *font = UI_FONT)
{
    ui_text(cx - iTextWidth(text, font, size) / 2.0, y, text, size, c, a, font);
}

void ui_text_right(double rx, double y, const char *text, int size, UiColor c, double a = 1.0, const char *font = UI_FONT)
{
    ui_text(rx - iTextWidth(text, font, size), y, text, size, c, a, font);
}

enum { UI_PRIMARY, UI_SECONDARY, UI_GHOST };

/* A button drawn inside its click box (x, y, w, h); it lifts a little under the mouse. */
void ui_button(double x, double y, double w, double h, const char *label, int style, int size = 40)
{
    int hot = ui_hover(x, y, w, h);
    double lift = hot ? 4 : 0;
    ui_color(UI_INK, 0.35);
    ui_rrect(x, y - 5, w, h, 18);                               // flat drop shadow
    UiColor fill = style == UI_PRIMARY ? UI_PINK : style == UI_SECONDARY ? UI_WHITE : UI_NAVY_2;
    UiColor ink = style == UI_SECONDARY ? UI_NAVY : UI_WHITE;
    if (hot && style == UI_SECONDARY) fill = UI_YELLOW;
    ui_color(fill, style == UI_GHOST ? (hot ? 1.0 : 0.85) : 1.0);
    ui_rrect(x, y + lift, w, h, 18);
    ui_text_center(x + w / 2, y + lift + h / 2 - size * 0.36, label, size, ink);
}

/* A rounded card for panels and dialogs. */
void ui_card(double x, double y, double w, double h, double a = 0.92)
{
    ui_color(UI_INK, 0.35);
    ui_rrect(x, y - 6, w, h, 26);
    ui_color(UI_NAVY_2, a);
    ui_rrect(x, y, w, h, 26);
}

/* The menu-style backdrop: navy with a few large soft circles and a ground stripe. */
void ui_backdrop()
{
    ui_color(UI_NAVY);
    iFilledRectangle(0, 0, 1280, 720);
    ui_color(UI_NAVY_2, 0.9);
    iFilledCircle(1180, 640, 260, 60);
    iFilledCircle(80, 60, 200, 60);
    ui_color(UI_PINK, 0.12);
    iFilledCircle(330, 690, 120, 50);
    ui_color(UI_TEAL, 0.10);
    iFilledCircle(720, 40, 150, 50);
}

void ui_logo(double x, double y)
{
    iShowImage(x, y, "assets/images/ui/logo.png");
}

/* ---- Levels ---------------------------------------------------------------------------- */

struct UiLevelTheme { UiColor sky, hills, hills_far; };

UiLevelTheme ui_level_theme(int level)
{
    if (level == 2) return {{123, 92, 214}, {98, 70, 186}, {111, 82, 200}};
    if (level == 3) return {{244, 162, 97}, {231, 111, 81}, {238, 137, 89}};
    return {{78, 168, 222}, {52, 132, 190}, {64, 150, 207}};
}

/* Sky, two layers of hills that scroll slower than the level (parallax), and the ground. */
void ui_level_background(int level, int scroll)
{
    UiLevelTheme t = ui_level_theme(level);
    ui_color(t.sky);
    iFilledRectangle(0, 0, 1280, 720);
    for (int layer = 0; layer < 2; layer++)
    {
        ui_color(layer ? t.hills : t.hills_far);
        double speed = layer ? 0.35 : 0.18, r = layer ? 230 : 300, spacing = layer ? 520 : 700;
        double offset = fmod(scroll * speed, spacing);
        for (double hx = -offset - spacing; hx < 1280 + spacing; hx += spacing)
            iFilledCircle(hx + spacing / 2, layer ? -60 : 10, r, 60);
    }
    ui_color(UI_INK);
    iFilledRectangle(0, 0, 1280, 65);                            // the floor the ball rolls on
    ui_color(UI_YELLOW);
    iFilledRectangle(0, 59, 1280, 6);
}

/* A block on its collision box; the accent edge marks the side the ball can stand on or hit. */
void ui_block(double x, double y, double w, double h, int hanging)
{
    if (x > 1280 || x + w < 0) return;
    ui_color(UI_INK, 0.25);
    iFilledRectangle(x + 8, y - 8, w, h);                        // flat shadow
    ui_color(UI_NAVY);
    iFilledRectangle(x, y, w, h);
    ui_color(UI_NAVY_2);
    for (double sy = y + 34; sy < y + h - 10; sy += 40)         // quiet stripes for texture
        iFilledRectangle(x + 12, sy, w - 24, 4);
    ui_color(hanging ? UI_PINK : UI_YELLOW);
    if (hanging) iFilledRectangle(x, y, w, 8);
    else         iFilledRectangle(x, y + h - 8, w, 8);
}

/* A row of spikes filling its collision box. */
void ui_spikes(double x, double y, double w, double h)
{
    if (x > 1280 || x + w < 0) return;
    // Teeth about as wide as they are tall (at most 34 px wide); tall narrow boxes stack them.
    int n = (int)(w / 34 + 0.999);
    if (n < 1) n = 1;
    double sw = w / n;
    double th = sw * 1.3;
    int rows = (int)(h / th);
    if (rows < 1) rows = 1;
    th = h / rows;
    ui_color(UI_PINK);
    for (int r = 0; r < rows; r++)
        for (int i = 0; i < n; i++)
        {
            double px[3] = {x + i * sw, x + (i + 1) * sw, x + i * sw + sw / 2};
            double py[3] = {y + r * th, y + r * th, y + (r + 1) * th};
            iFilledPolygon(px, py, 3);
        }
    ui_color(UI_INK, 0.35);
    iFilledRectangle(x, y, w, 5);
}

/* The finish: a pole with a waving checkered flag, in the space the old finish picture used. */
void ui_finish(double x, double y, int frame)
{
    if (x > 1280 || x + 140 < 0) return;
    ui_color(UI_WHITE);
    iFilledRectangle(x + 10, y, 8, 183);
    iFilledCircle(x + 14, y + 186, 8, 20);
    for (int row = 0; row < 3; row++)
        for (int col = 0; col < 5; col++)
        {
            double wave = sin((col + frame) * 1.2) * 4;
            ui_color(((row + col) % 2) ? UI_INK : UI_WHITE);
            iFilledRectangle(x + 18 + col * 22, y + 118 + row * 20 + wave, 22, 20);
        }
}

/* The top bar: health as a bar, the sound toggle in the middle, the score on the right. */
void ui_hud(int health, int score, int sound_on)
{
    ui_color(UI_NAVY);
    iFilledRectangle(0, 620, 1280, 100);
    ui_color(UI_INK, 0.5);
    iFilledRectangle(0, 614, 1280, 6);

    ui_text(28, 680, "HEALTH", 22, UI_MUTED);
    ui_color(UI_INK);
    ui_rrect(28, 638, 300, 30, 15);
    UiColor bar = health > 60 ? UI_TEAL : health > 30 ? UI_YELLOW : UI_PINK;
    if (health > 0)
    {
        ui_color(bar);
        ui_rrect(28, 638, 300 * health / 100.0, 30, 15);
    }
    char hp[16];
    snprintf(hp, sizeof hp, "%d", health);
    ui_text(342, 638, hp, 32, UI_WHITE);

    // Sound toggle, centred in its click box (560..630, 645..715).
    ui_color(sound_on ? UI_TEAL : UI_PINK);
    iFilledCircle(595, 680, 30, 40);
    ui_color(UI_WHITE);
    double sx[4] = {579, 589, 589, 579}, sy[4] = {672, 672, 688, 688};
    iFilledPolygon(sx, sy, 4);
    double cx[4] = {589, 601, 601, 589}, cy[4] = {672, 662, 698, 688};
    iFilledPolygon(cx, cy, 4);
    if (sound_on)
    {
        iFilledRectangle(606, 676, 4, 8);
        iFilledRectangle(613, 671, 4, 18);
    }
    else
    {
        double lx[4] = {604, 608, 619, 615}, ly[4] = {668, 665, 692, 695};
        iFilledPolygon(lx, ly, 4);
    }

    ui_text_right(1252, 680, "SCORE", 22, UI_MUTED);
    char sc[16];
    snprintf(sc, sizeof sc, "%d", score);
    ui_text_right(1252, 632, sc, 44, UI_WHITE);
}

/* A small rounded label, used for hints over the level. */
void ui_pill(double x, double y, const char *text, int size, UiColor bg, UiColor ink, double a = 0.85)
{
    int w = iTextWidth(text, UI_FONT, size) + 32;
    ui_color(bg, a);
    ui_rrect(x, y, w, size + 18, (size + 18) / 2.0);
    ui_text(x + 16, y + 10, text, size, ink);
}

void ui_pill_center(double cx, double y, const char *text, int size, UiColor bg, UiColor ink, double a = 0.85)
{
    ui_pill(cx - (iTextWidth(text, UI_FONT, size) + 32) / 2.0, y, text, size, bg, ink, a);
}
