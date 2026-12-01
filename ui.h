/*
 * ui.h: Bounce Classic's look for menus, panels and the in-game bar. A glossy 3D style: buttons
 * and cards have a colour gradient, a shine across the top, a darker lip underneath so they
 * stand up off the screen, a light rim and a soft shadow. Panels are deep navy glass over the
 * moving world scenery. Antonio for text, and the original chalk logo.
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
int ui_hot_any = 0;                     // set when anything under the mouse reacts to it this frame
double ui_mouse_ms = 0;                 // when the mouse last moved (glutGet(GLUT_ELAPSED_TIME))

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
    int hot = ui_mouse_x >= x && ui_mouse_x <= x + w && ui_mouse_y >= y && ui_mouse_y <= y + h;
    if (hot) ui_hot_any = 1;
    return hot;
}

/* The game's own pointer: a large white arrow with a dark outline, so it shows on every
   background. Over something clickable it turns yellow and gets a ring. Drawn last each frame. */
void ui_cursor_shape(double x, double y, double dx, double dy)
{
    const double k = 1.35;   // arrow size; 1.0 is about 21 x 37 game pixels
    double hx[3] = {x + dx, x + dx, x + dx + 21 * k};
    double hy[3] = {y + dy, y + dy - 30 * k, y + dy - 22 * k};
    double sx[4] = {x + dx + 6 * k, x + dx + 11 * k, x + dx + 18 * k, x + dx + 13 * k};
    double sy[4] = {y + dy - 20 * k, y + dy - 22 * k, y + dy - 35 * k, y + dy - 37 * k};
    iFilledPolygon(hx, hy, 3);   // the head and the stem are each convex,
    iFilledPolygon(sx, sy, 4);   // so GL_POLYGON fills them correctly
}

void ui_cursor(double alpha)
{
    if (ui_mouse_x < 0 || alpha <= 0.01) return;
    double x = ui_mouse_x, y = ui_mouse_y;
    if (ui_hot_any) {
        ui_color(UI_YELLOW, 0.35 * alpha);
        iFilledCircle(x, y, 22, 40);
        ui_color(UI_INK, 0.85 * alpha);
        for (double r = 22; r <= 25; r += 1) iCircle(x, y, r, 48);     // dark edge, so the ring shows on yellow too
        ui_color(UI_YELLOW, alpha);
        for (double r = 19; r <= 22; r += 1) iCircle(x, y, r, 48);
    }
    ui_color(UI_INK, 0.30 * alpha);
    ui_cursor_shape(x, y, 4, -5);                                  // soft drop shadow
    ui_color(UI_INK, alpha);
    const double o = 3.0;
    double ox[8] = {-o, o, 0, 0, -o, o, -o, o}, oy[8] = {0, 0, -o, o, -o, -o, o, o};
    for (int i = 0; i < 8; i++) ui_cursor_shape(x, y, ox[i], oy[i]);   // dark outline
    ui_color(ui_hot_any ? UI_YELLOW : UI_WHITE, alpha);
    ui_cursor_shape(x, y, 0, 0);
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

enum { UI_PRIMARY, UI_SECONDARY, UI_GHOST, UI_LOCKED, UI_HOT };

/* ---- Gradients and depth ------------------------------------------------------------------- */
static UiColor ui_mix(UiColor a, UiColor b, double t)
{
    UiColor c = {(int)(a.r + (b.r - a.r) * t), (int)(a.g + (b.g - a.g) * t), (int)(a.b + (b.b - a.b) * t)};
    return c;
}

static int ui_rr_points(double x, double y, double w, double h, double r, double *px, double *py)
{
    if (r > w / 2) r = w / 2;
    if (r > h / 2) r = h / 2;
    if (r < 0) r = 0;
    const int seg = 10;
    double cx[4] = {x + w - r, x + r, x + r, x + w - r};
    double cy[4] = {y + h - r, y + h - r, y + r, y + r};
    int n = 0;
    for (int c = 0; c < 4; c++)
        for (int i = 0; i <= seg; i++) {
            double a = (c * 90 + i * 90.0 / seg) * 3.14159265 / 180;
            px[n] = cx[c] + r * cos(a);
            py[n] = cy[c] + r * sin(a);
            n++;
        }
    return n;
}

/* A rounded rectangle shaded from `top` (at its top edge) to `bot` (at its bottom edge). */
void ui_rrect_grad(double x, double y, double w, double h, double r, UiColor top, double ta, UiColor bot, double ba)
{
    if (w <= 0 || h <= 0) return;
    double px[48], py[48];
    int n = ui_rr_points(x, y, w, h, r, px, py);
    glBegin(GL_TRIANGLE_FAN);
    UiColor m = ui_mix(bot, top, 0.5);
    glColor4f(m.r / 255.0, m.g / 255.0, m.b / 255.0, (ta + ba) / 2);
    glVertex2f(x + w / 2, y + h / 2);
    for (int i = 0; i <= n; i++) {
        int k = i % n;
        double t = (py[k] - y) / h;
        UiColor c = ui_mix(bot, top, t);
        glColor4f(c.r / 255.0, c.g / 255.0, c.b / 255.0, ba + (ta - ba) * t);
        glVertex2f(px[k], py[k]);
    }
    glEnd();
}

/* A thin outline around a rounded rectangle. */
void ui_rim(double x, double y, double w, double h, double r, UiColor c, double a, double width = 1.5)
{
    double px[48], py[48];
    int n = ui_rr_points(x, y, w, h, r, px, py);
    glLineWidth(width);
    glEnable(GL_LINE_SMOOTH);
    glColor4f(c.r / 255.0, c.g / 255.0, c.b / 255.0, a);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < n; i++) glVertex2f(px[i], py[i]);
    glEnd();
    glDisable(GL_LINE_SMOOTH);
    glLineWidth(1);
}

/* A soft shadow: a stack of faint, growing shapes below the box. */
void ui_shadow(double x, double y, double w, double h, double r, double spread = 14, double alpha = 0.38, double dy = -7)
{
    const int layers = 7;
    for (int i = layers; i >= 1; i--) {
        double e = spread * i / layers;
        ui_color(UI_INK, alpha / layers * 1.6);
        ui_rrect(x - e * 0.6, y + dy - e, w + e * 1.2, h + e * 1.2, r + e);
    }
}

/* A circle shaded from `inner` at its centre to `outer` at its rim. */
void ui_disc(double cx, double cy, double r, UiColor inner, double ia, UiColor outer, double oa, double ox = 0, double oy = 0)
{
    glBegin(GL_TRIANGLE_FAN);
    glColor4f(inner.r / 255.0, inner.g / 255.0, inner.b / 255.0, ia);
    glVertex2f(cx + ox, cy + oy);
    glColor4f(outer.r / 255.0, outer.g / 255.0, outer.b / 255.0, oa);
    for (int i = 0; i <= 48; i++) {
        double a = i * 2 * 3.14159265 / 48;
        glVertex2f(cx + r * cos(a), cy + r * sin(a));
    }
    glEnd();
}

struct UiStyle { UiColor top, bot, lip, ink; };

UiStyle ui_style(int style)
{
    switch (style) {
    case UI_PRIMARY: return {{255, 128, 156}, {219, 44, 94}, {140, 20, 58}, UI_WHITE};
    case UI_SECONDARY: return {{255, 255, 255}, {212, 222, 244}, {128, 142, 186}, UI_NAVY};
    case UI_HOT: return {{255, 236, 160}, {255, 182, 58}, {186, 118, 18}, UI_NAVY};
    case UI_LOCKED: return {{46, 62, 106}, {28, 40, 76}, {12, 19, 40}, UI_MUTED};
    default: return {{74, 102, 164}, {34, 50, 96}, {12, 20, 44}, UI_WHITE};
    }
}

/* A glossy 3D box: shadow, darker lip, gradient face, shine on the top half and a light rim.
   Returns how far it is lifted (it rises a little when `hot`). */
double ui_box(double x, double y, double w, double h, double r, int style, int hot = 0, double depth = 6)
{
    if (hot && style == UI_SECONDARY) style = UI_HOT;
    UiStyle st = ui_style(style);
    double lift = hot ? 3 : 0;
    ui_shadow(x, y, w, h, r, 12, hot ? 0.5 : 0.38, -depth - 2);
    if (hot) {
        ui_color(st.top, 0.40);
        ui_rrect(x - 6, y + lift - 6 - depth, w + 12, h + depth + 12, r + 6);
    }
    ui_rrect_grad(x, y + lift - depth, w, h, r, st.lip, 1.0, ui_mix(st.lip, UI_INK, 0.35), 1.0);
    ui_rrect_grad(x, y + lift, w, h, r, st.top, 1.0, st.bot, 1.0);
    double gh = h * 0.48;
    ui_rrect_grad(x + 3, y + lift + h - gh - 2, w - 6, gh, r - 3 > gh / 2 ? gh / 2 : r - 3, UI_WHITE, style == UI_SECONDARY || style == UI_HOT ? 0.55 : (style == UI_LOCKED ? 0.10 : 0.30), UI_WHITE, 0.02);
    ui_rim(x + 0.5, y + lift + 0.5, w - 1, h - 1, r, UI_WHITE, style == UI_LOCKED ? 0.12 : 0.35);
    return lift;
}

/* Text with a soft dark shadow under it, for titles and labels on top of scenery. */
void ui_text_shadow(double x, double y, const char *text, int size, UiColor c, double a = 1.0, const char *font = UI_FONT)
{
    ui_color(UI_INK, 0.45 * a);
    iShowText(x + 2, y - 3, text, font, size);
    ui_color(c, a);
    iShowText(x, y, text, font, size);
}

void ui_title(double x, double y, const char *text, int size, UiColor c = UI_WHITE)
{
    ui_text_shadow(x, y, text, size, c);
}

void ui_title_center(double cx, double y, const char *text, int size, UiColor c = UI_WHITE)
{
    ui_text_shadow(cx - iTextWidth(text, UI_FONT, size) / 2.0, y, text, size, c);
}

/* A button drawn inside its click box (x, y, w, h); it lifts a little under the mouse. */
void ui_button(double x, double y, double w, double h, const char *label, int style, int size = 40)
{
    int hot = ui_hover(x, y, w, h);
    double lift = ui_box(x, y, w, h, h * 0.32, style, hot);
    UiStyle st = ui_style(hot && style == UI_SECONDARY ? UI_HOT : style);
    double ty = y + lift + h / 2 - size * 0.36;
    double tx = x + w / 2 - iTextWidth(label, UI_FONT, size) / 2.0;
    if (st.ink.r > 200) { ui_color(UI_INK, 0.35); iShowText(tx + 1, ty - 2, label, UI_FONT, size); }
    ui_color(st.ink);
    iShowText(tx, ty, label, UI_FONT, size);
}

/* A rounded card for panels and dialogs. */
void ui_card(double x, double y, double w, double h, double a = 0.92)
{
    ui_shadow(x, y, w, h, 26, 22, 0.45, -10);
    ui_rrect_grad(x, y, w, h, 26, {44, 64, 116}, a, {18, 28, 58}, a);
    ui_rrect_grad(x + 3, y + h - 46, w - 6, 43, 23, UI_WHITE, 0.14, UI_WHITE, 0.0);
    ui_rim(x + 0.5, y + 0.5, w - 1, h - 1, 26, UI_WHITE, 0.22);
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
    double h = size + 18;
    ui_shadow(x, y, w, h, h / 2, 8, 0.3 * a, -4);
    ui_rrect_grad(x, y, w, h, h / 2, ui_mix(bg, UI_WHITE, 0.18), a, ui_mix(bg, UI_INK, 0.25), a);
    ui_rrect_grad(x + 3, y + h * 0.5, w - 6, h * 0.5 - 3, h / 4, UI_WHITE, 0.22 * a, UI_WHITE, 0.0);
    ui_rim(x + 0.5, y + 0.5, w - 1, h - 1, h / 2, UI_WHITE, 0.25 * a);
    ui_text(x + 16, y + 10, text, size, ink);
}

void ui_pill_center(double cx, double y, const char *text, int size, UiColor bg, UiColor ink, double a = 0.85)
{
    ui_pill(cx - (iTextWidth(text, UI_FONT, size) + 32) / 2.0, y, text, size, bg, ink, a);
}

/* A see-through glass panel, used over the moving scenery. */
void ui_glass(double x, double y, double w, double h, double r = 24, double a = 0.72)
{
    ui_shadow(x, y, w, h, r, 20, 0.4, -8);
    ui_rrect_grad(x, y, w, h, r, {40, 60, 112}, a, {14, 22, 48}, a + 0.08 > 1 ? 1 : a + 0.08);
    double hl = h * 0.45 < 44 ? h * 0.45 : 44;
    ui_rrect_grad(x + 3, y + h - hl - 3, w - 6, hl, r - 3 < hl / 2 ? r - 3 : hl / 2, UI_WHITE, 0.13, UI_WHITE, 0.0);
    ui_rim(x + 0.5, y + 0.5, w - 1, h - 1, r, UI_WHITE, 0.2);
}

/* A dark sunken chip inside a panel, for a number with its icon. */
void ui_chip(double x, double y, double w, double h)
{
    ui_rrect_grad(x, y, w, h, h / 2, UI_INK, 0.75, {28, 40, 76}, 0.75);
    ui_rim(x + 0.5, y + 0.5, w - 1, h - 1, h / 2, UI_WHITE, 0.10);
}

/* A round glossy button (pause, sound). */
void ui_round_button(double cx, double cy, double r, UiColor fill)
{
    int hot = ui_hover(cx - r, cy - r, 2 * r, 2 * r);
    if (hot) fill = UI_YELLOW;
    ui_disc(cx, cy - 5, r + 6, UI_INK, 0.35, UI_INK, 0.0);
    ui_disc(cx, cy - 3, r, ui_mix(fill, UI_INK, 0.55), 1, ui_mix(fill, UI_INK, 0.55), 1);
    ui_disc(cx, cy, r, ui_mix(fill, UI_WHITE, 0.3), 1, ui_mix(fill, UI_INK, 0.2), 1, -r * 0.25, r * 0.35);
    ui_color(UI_WHITE, 0.3);
    iFilledEllipse(cx, cy + r * 0.45, r * 0.62, r * 0.32, 30);
    glColor4f(1, 1, 1, 0.35);
    glLineWidth(1.5);
    glEnable(GL_LINE_SMOOTH);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < 48; i++) { double a = i * 2 * 3.14159265 / 48; glVertex2f(cx + r * cos(a), cy + r * sin(a)); }
    glEnd();
    glDisable(GL_LINE_SMOOTH);
    glLineWidth(1);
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
    ui_rrect_grad(x, y, w, h, h / 2, UI_INK, 0.85, {30, 44, 80}, 0.85);
    if (frac > 0) {
        double fw = w * frac < h ? h : w * frac;
        ui_rrect_grad(x, y, fw, h, h / 2, ui_mix(c, UI_WHITE, 0.35), 1, ui_mix(c, UI_INK, 0.2), 1);
        ui_rrect_grad(x + 2, y + h * 0.5, fw - 4, h * 0.4, h / 4, UI_WHITE, 0.4, UI_WHITE, 0.0);
    }
}
