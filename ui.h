/*
 * ui.h: Bounce Classic's look for menus, panels and the in-game bar. A modern flat style: a deep
 * navy base, a bold palette of pink, yellow and teal, rounded shapes, Antonio for text, and the
 * original chalk logo. Panels are see-through glass over the moving world scenery.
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

/* A see-through glass panel, used over the moving scenery. */
void ui_glass(double x, double y, double w, double h, double r = 24, double a = 0.72)
{
    ui_color(UI_INK, 0.30);
    ui_rrect(x, y - 6, w, h, r);
    ui_color(UI_NAVY, a);
    ui_rrect(x, y, w, h, r);
    double hl = h * 0.35 < 34 ? h * 0.35 : 34;
    ui_color(UI_WHITE, 0.07);
    ui_rrect(x + 3, y + h - 3 - hl, w - 6, hl, r - 3 < hl / 2 ? hl / 2 : r - 3);
}

/* A round icon button (pause, sound, back). */
void ui_round_button(double cx, double cy, double r, UiColor fill)
{
    int hot = ui_hover(cx - r, cy - r, 2 * r, 2 * r);
    ui_color(UI_INK, 0.35);
    iFilledCircle(cx, cy - 4, r, 40);
    ui_color(hot ? UI_YELLOW : fill);
    iFilledCircle(cx, cy, r, 40);
}

/* Speaker glyph, crossed out when muted. */
void ui_speaker(double cx, double cy, int on, UiColor ink)
{
    ui_color(ink);
    double sx[4] = {cx - 14, cx - 6, cx - 6, cx - 14}, sy[4] = {cy - 6, cy - 6, cy + 6, cy + 6};
    iFilledPolygon(sx, sy, 4);
    double kx[4] = {cx - 6, cx + 4, cx + 4, cx - 6}, ky[4] = {cy - 6, cy - 15, cy + 15, cy + 6};
    iFilledPolygon(kx, ky, 4);
    if (on) { iFilledRectangle(cx + 8, cy - 4, 3, 8); iFilledRectangle(cx + 14, cy - 8, 3, 16); }
    else { double lx[4] = {cx + 6, cx + 9, cx + 19, cx + 16}, ly[4] = {cy - 11, cy - 13, cy + 11, cy + 13}; iFilledPolygon(lx, ly, 4); }
}

/* Two bars for pause. */
void ui_pause_glyph(double cx, double cy, UiColor ink)
{
    ui_color(ink);
    iFilledRectangle(cx - 9, cy - 11, 6, 22);
    iFilledRectangle(cx + 3, cy - 11, 6, 22);
}

/* A thin progress bar. */
void ui_bar(double x, double y, double w, double h, double frac, UiColor c)
{
    if (frac < 0) frac = 0;
    if (frac > 1) frac = 1;
    ui_color(UI_INK, 0.6);
    ui_rrect(x, y, w, h, h / 2);
    if (frac > 0) { ui_color(c); ui_rrect(x, y, w * frac < h ? h : w * frac, h, h / 2); }
}
