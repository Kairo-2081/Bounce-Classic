#include "iGraphics.h"
#define BALL_WIDTH 90
#define BALL_HEIGHT 90
#include "iSound.h"
#include "iFont.h"
#include "ui.h"

// Coordinates of blocks and spikes

typedef struct{
    int x1;
    int y1;
    int x2;
    int y2;
    int n;
}coordinates;

//Prototypes

void mute_function();
void show_score(bool f);
void update_spider();
void collision_upperblock(coordinates*upblock,int n);
void collision_lowerblock(coordinates*downblock,int n);
void jumpblock();
void start_game();
void gameover();
void leaderboard();
void help();
void jump();
void Load_blocks(int n,int n1,int n2, int n3,coordinates*upblocks,coordinates*downblocks , coordinates*spikes);
void load_game();
void spike(coordinates*spikes,int n);
void healthReduce();
void Finished(int y1);
void Load_spider(int n,coordinates*ptr);
void collision_spider(int n2,coordinates*ptr);
void Load_spider_sprite();
void update_saved();
int save_to_leaderboard(const char *name, int score);
void Take_name();
void move_ball(unsigned char key);
void touch_roll();
void draw_touch_controls();
int touch_control_at(int mx, int my);
void draw_touch_button(int which, double x, double y, double r, int active);
void draw_touch_rows(double left, double top);
void draw_touch_tutorial();
void phone_guide();
void draw_menu();
void session_game_start();
void session_game_end(int how);
void my_scores();
void draw_level_overlay();
void draw_name_keyboard();
int name_key_at(int mx, int my);

//Global Variables

int soundOn=1;
int scoreIncrease=1;
bool aa = true;
int initialized=0;
int sound;
int r = 0;
int can_jump = 0,lv=0;
int touching_spike =0 ;
int freeze_frame = 0,touching_right=0,touching_left=0;
char ball_sprite[100];
int pressed =0,x=0,v=10;
int x_ball=640,s=1,c=0,block_num=0;
int floor_game =65,level =1,j=0,g=150,score =0;
int health = 100,y=floor_game;
int sp_y = 70,direction=1,sp_speed=100,touching_sp=0;
char leaderboard_lines[5][100];
int leaderboard_count = 0;

// Touch controls, for playing on a phone or tablet (for example through LiveNiro's Run live).
// A phone can tap but not hold a key, so: tap Front and the ball keeps rolling forward, tap Back
// and it rolls backward, and a tap anywhere else (or on Jump) jumps. The buttons appear on the
// first tap during a level, with a short tutorial the first time, and hide again as soon as a
// real arrow key is pressed. The main menu's "Phone controls" button shows the same guide.
int touch_mode = 0;       // 1 while the on-screen buttons are shown
int touch_dir = 0;        // -1 rolling back, 1 rolling forward, 0 still
int touch_tutorial = 0;   // 1 while the first-time tutorial card is on screen
int touch_tutorial_seen = 0;
// "My scores": every game played since the game was opened (one visitor's session in Run live).
// Kept in memory only; the leaderboard is the all-time record.
enum { END_FINISHED, END_GAME_OVER, END_QUIT };
struct SessionGame { int score, level, how, seconds; };
const int SESSION_MAX = 40;
SessionGame session_games[SESSION_MAX];
int session_count = 0;        // games recorded (the oldest are dropped past SESSION_MAX)
int session_total = 0;        // games played in all, for numbering
int session_playing = 0;      // a game is under way and not yet recorded
int session_started_ms = 0;
const int MY_SCORES_X = 110, MY_SCORES_Y = 28, MY_SCORES_W = 240, MY_SCORES_H = 64;   // menu button

const int PHONE_BTN_X = 850, PHONE_BTN_Y = 95, PHONE_BTN_W = 300, PHONE_BTN_H = 85;   // menu button
enum { TOUCH_NONE, TOUCH_LEFT, TOUCH_RIGHT, TOUCH_JUMP };
const int TOUCH_R = 58;                          // button radius
const int TOUCH_LEFT_X = 95, TOUCH_RIGHT_X = 245, TOUCH_JUMP_X = 1185, TOUCH_Y = 150;
char player_name[100] = "";
int name_index = 0;
int entering_name = 0;


//coordinates

coordinates level1_upblock[]{
    {465,275,1015,625,1},
    {1920,260,2200,630,2},
    {3015,540,3200,630,3},
    {4020,282,4200,630,4},
    {6020,255,6210,630,5},
    {6750,260,6935,630,6},
    {7485,260,7670,630,7},
    {9030,260,9215,630,8},
    {10030,260,10210,630,9}
};

coordinates level2_upblock[]{
    {2420,245,2600,650,1},
    {3160,450,3340,650,2},
    {6120,245,6300,650,3},
    {8150,245,8350,650,4},
    {9170,450,9360,650,5}
};

coordinates level3_upblock[]{
    {900,445,1060,650,1},
    {3900,445,4070,650,2},
    {5820,445,6010,650,3},
    {6700,535,7160,650,4}
};

coordinates level1_downblock[]{
    {1285,76,1470,430,1},
    {2370,77,2560,340,2},
    {2560,270,2740,340,3},
    {2920,270,3020,345,4},
    {3020,270,3200,345,5},
    {3200,270,3300,345,6},
    {3480,270,3650,345,7},
    {3650,77,3860,350,8},
    {6390,77,6570,410,9},
    {7110,77,7320,410,10},
    {7860,77,8040,410,11},
    {8400,77,8580,245,12},
    {8580,77,8670,170,13},
    {8670,77,8900,345,14},
    {9400,77,9580,345,15},
    {9580,77,9675,170,16},
    {9675,77,9860,245,17}
};

coordinates level2_downblock[]{
    {1400,70,1570,420,1},
    {1570,340,2040,420,2},
    {2040,260,2220,420,3},
    {2780,70,2970,430,4},
    {3800,70,4260,430,5},
    {9170,70,9360,240,6}
};

coordinates level3_downblock[]{
    {890,70,1160,260,1},
    {1700,70,2130,160,2},
    {3800,70,3900,160,3},
    {3900,70,4070,260,4},
    {5120,270,5300,350,5},
    {5820,70,6010,260,6},
    {6710,70,6810,260,7},
    {7080,70,7160,260,8},
    {7770,70,7950,260,9},
    {8560,70,8920,260,10},
    {9270,70,9620,260,11},
    {9620,70,9870,170,12},
    {10050,270,10230,350,13},
    {10760,70,10940,148,14},
    {11200,180,11290,260,15},
    {11290,180,11380,350,16},
    {11380,270,11470,350,17}
};

coordinates level1_sprite[]{
    {1585,77,1620,170,1},
    {2760,77,2800,170,2},
    {3310,77,3350,170,3},
    {4680,77,4720,170,4},
    {4950,77,5000,170,5},
    {5310,77,5360,170,6},
    {5680,77,5730,170,7},
    {8600,167,8630,270,8},
    {9600,167,9640,260,9}
};

coordinates level2_sprite[]{
    {1190,70,1220,180,1},
    {1850,70,1890,190,2},
    {3040,70,3080,200,3},
    {3660,70,3700,200,4},
    {4370,70,4400,200,5},
    {5000,70,5050,150,6},
    {5950,70,6000,150,7},
    {6500,70,6560,220,8},
    {7040,70,7090,200,9},
    {7600,70,7650,250,10},
    {8460,70,8480,250,11}
};

coordinates level3_sprite[]{
    {360,77,410,220,1},
    {730,77,780,220,2},
    {1180,77,1210,200,3},
    {2020,165,2060,265,4},
    {2250,77,2280,200,5},
    {3810,170,3850,280,6},
    {4250,77,4300,220,7},
    {4820,77,4870,220,8},
    {5380,77,5420,180,9},
    {6310,77,6370,240,10},
    {6550,77,6590,240,11},
    {7290,77,7330,230,12},
    {7650,77,7690,220,13},
    {8720,270,8800,360,14},
    {9420,270,9470,390,15},
    {11410,77,11450,210,16}
};

coordinates level2_spider[]{
    {4530,70,4720,620,1},
    {5100,70,5290,620,2},
    {5640,70,5830,620,3},
    {8620,70,5810,620,4},
};

coordinates level3_spider[]{
    {1390,70,1580,620,1},
    {2470,70,2660,620,2},
    {2680,70,2870,620,3},
    {2890,70,3080,620,4},
    {3200,70,3390,620,5},
    {3390,70,3580,620,6},
    {4470,70,4660,620,7},
    {5430,70,5620,620,8},
    {8100,70,8290,620,9},
    {8300,70,8490,620,10}
};

//functions

void change_state(){
    if(pressed == 0){
        pressed = 1;
        iResumeTimer(0);
    }
    update_spider();
}

int main(int argc, char *argv[])
{
    iSetTimer(500,change_state);
    iSetTimer(200,jump);
    iSetTimer(300,healthReduce);
    iSetTimer(33,touch_roll);   // about the speed of a held arrow key
    iWindowedMode(1280, 720, "Bounce Classico");
    iStartMainLoop();
    iInitializeSound();
    return 0;
}

/*
function iDraw() is called again and again by the system.
*/
void iDraw()
{
    iClear();
    if(pressed == 0){
        ui_backdrop();
        ui_logo(393, 200);
        ui_text_center(640, 120, "Loading...", 40, UI_MUTED);
    }
    else if(pressed == 1){
        draw_menu();
    }
    else if(pressed == 2){
        start_game();
        if (touch_mode && !entering_name) draw_touch_controls();
        if (touch_tutorial) draw_touch_tutorial();
    }
    else if(pressed == 3){
        load_game();
    }
    else if(pressed == 4){
        leaderboard();
   }
    else if(pressed == 5){
        help();
    }
    else if(pressed ==6 ){
        gameover();
    }
    else if(pressed == 9){
        my_scores();
    }
    else if(pressed == 8){
        phone_guide();
    }
    else if(pressed == 7){
        if(entering_name){
            Take_name();
        }
}


}

/*
function iKeyPress() is called whenever the user hits a key in keyboard.
key- holds the ASCII value of the key pressed.
*/
void iKeyPress(unsigned char key)
{
    if (entering_name) {
        if (key == '\r') {
            if (name_index == 0) return;

            save_to_leaderboard(player_name, score);
            pressed = 1;
            entering_name = 0;
            return;
        }
        else if (key == '\b') {
            if (name_index > 0) {
                name_index--;
                player_name[name_index] = '\0';
            }
            return;
        }
        else if (name_index < 99 && (
            (key >= 'a' && key <= 'z') ||
            (key >= 'A' && key <= 'Z') ||
            key == ' ')) {
            player_name[name_index++] = key;
            player_name[name_index] = '\0';
            return;
        }
    }

    switch (key)
    {
        case 'c':
            c = 1;
            if (pressed == 4 || pressed == 6 || pressed == 7 || pressed == 8 || pressed == 9)
                pressed = 1;
            break;
        case 'f':
            freeze_frame = 0;
            break;
        case 'n':
            break;
        default:
            break;
    }
}



/*
function iSpecialKeyPress() is called whenver user hits special keys likefunction
keys, home, end, pg up, pg down, arraows etc. you have to use
appropriate constants to detect them. A list is:
GLUT_KEY_F1, GLUT_KEY_F2, GLUT_KEY_F3, GLUT_KEY_F4, GLUT_KEY_F5, GLUT_KEY_F6,
GLUT_KEY_F7, GLUT_KEY_F8, GLUT_KEY_F9, GLUT_KEY_F10, GLUT_KEY_F11,
GLUT_KEY_F12, GLUT_KEY_LEFT, GLUT_KEY_UP, GLUT_KEY_RIGHT, GLUT_KEY_DOWN,
GLUT_KEY_PAGE_UP, GLUT_KEY_PAGE_DOWN, GLUT_KEY_HOME, GLUT_KEY_END,
GLUT_KEY_INSERT */
void iSpecialKeyPress(unsigned char key)
{
    switch (key)
    {
    case GLUT_KEY_HOME:
        if (pressed == 2) session_game_end(END_QUIT);
        pressed=1;
        break;
    case GLUT_KEY_END:
        update_saved();
        iCloseWindow();
        break;
    case GLUT_KEY_RIGHT:
    case GLUT_KEY_LEFT:
    case GLUT_KEY_UP:
        touch_mode = 0;   // a keyboard player: hide the touch buttons
        touch_dir = 0;
        touch_tutorial = 0;
        move_ball(key);
        break;
    default:
        break;
    }
}

void session_game_start()
{
    session_playing = 1;
    session_started_ms = glutGet(GLUT_ELAPSED_TIME);
}

/* Records the game under way, once, however it ended. */
void session_game_end(int how)
{
    if (!session_playing) return;
    session_playing = 0;
    if (session_count == SESSION_MAX) {                       // keep the newest SESSION_MAX
        for (int i = 1; i < SESSION_MAX; i++) session_games[i - 1] = session_games[i];
        session_count--;
    }
    SessionGame g;
    g.score = score;
    g.level = level;
    g.how = how;
    g.seconds = (glutGet(GLUT_ELAPSED_TIME) - session_started_ms) / 1000;
    session_games[session_count++] = g;
    session_total++;
}

/* The "My scores" screen: this session's games, newest first, the best one highlighted. */
void my_scores()
{
    ui_backdrop();
    ui_text(80, 620, "My scores", 64, UI_WHITE);
    ui_text(80, 585, "Every game since you opened Bounce. They're cleared when you close it.", 24, UI_MUTED, 1.0, UI_FONT_THIN);
    if (session_count == 0) {
        ui_card(240, 250, 800, 200);
        ui_text_center(640, 375, "No games yet this session", 40, UI_WHITE);
        ui_text_center(640, 320, "Play one, and it shows up here.", 28, UI_MUTED, 1.0, UI_FONT_THIN);
        ui_text_center(640, 40, "Tap, or press C, to go back", 26, UI_YELLOW);
        return;
    }
    int best = 0, sum = 0;
    for (int i = 0; i < session_count; i++) {
        sum += session_games[i].score;
        if (session_games[i].score > session_games[best].score) best = i;
    }
    // Summary tiles.
    const char *labels[3] = {"GAMES", "BEST", "AVERAGE"};
    char values[3][16];
    snprintf(values[0], 16, "%d", session_total);
    snprintf(values[1], 16, "%d", session_games[best].score);
    snprintf(values[2], 16, "%d", sum / session_count);
    for (int t = 0; t < 3; t++) {
        double tx = 80 + t * 250;
        ui_card(tx, 455, 220, 100);
        ui_text(tx + 24, 518, labels[t], 22, t == 1 ? UI_YELLOW : UI_MUTED);
        ui_text(tx + 24, 470, values[t], 44, UI_WHITE);
    }
    // The list, newest first; as many as fit.
    ui_card(80, 90, 1120, 340);
    ui_text(120, 392, "GAME", 20, UI_MUTED);
    ui_text(260, 392, "SCORE", 20, UI_MUTED);
    ui_text(450, 392, "LEVEL", 20, UI_MUTED);
    ui_text(600, 392, "HOW IT ENDED", 20, UI_MUTED);
    ui_text_right(1160, 392, "TIME", 20, UI_MUTED);
    const char *how[3] = {"Finished!", "Game over", "Quit to menu"};
    UiColor how_color[3] = {UI_TEAL, UI_PINK, UI_MUTED};
    int shown = session_count < 6 ? session_count : 6;
    for (int k = 0; k < shown; k++) {
        int i = session_count - 1 - k;
        const SessionGame &g = session_games[i];
        double ry = 336 - k * 46;
        if (i == best) {
            ui_color(UI_YELLOW, 0.16);
            ui_rrect(100, ry - 10, 1080, 42, 14);
        }
        char buf[32];
        snprintf(buf, sizeof buf, "#%d", session_total - k);
        ui_text(120, ry, buf, 28, UI_MUTED);
        snprintf(buf, sizeof buf, "%d", g.score);
        ui_text(260, ry, buf, 30, i == best ? UI_YELLOW : UI_WHITE);
        if (i == best) ui_text(260 + iTextWidth(buf, UI_FONT, 30) + 12, ry + 4, "BEST", 18, UI_YELLOW);
        snprintf(buf, sizeof buf, "%d of 3", g.level);
        ui_text(450, ry, buf, 28, UI_WHITE, 1.0, UI_FONT_THIN);
        ui_text(600, ry, how[g.how], 28, how_color[g.how]);
        snprintf(buf, sizeof buf, "%d:%02d", g.seconds / 60, g.seconds % 60);
        ui_text_right(1160, ry, buf, 28, UI_WHITE, 1.0, UI_FONT_THIN);
    }
    if (session_count > shown)
        ui_text_center(640, 104, "Showing your latest 6 games", 20, UI_MUTED, 1.0, UI_FONT_THIN);
    ui_text_center(640, 40, "Tap, or press C, to go back", 26, UI_YELLOW);
}

/* What sits over a level: the top bar, the save hint, and the "stuck" message. */
void draw_level_overlay()
{
    ui_hud(health, score, soundOn);
    ui_pill(16, 568, "END saves your game", 20, UI_INK, UI_WHITE, 0.45);
    if (freeze_frame == 1)
        ui_pill_center(640, 520, "Stuck! Press F or tap to continue", 26, UI_INK, UI_WHITE, 0.8);
}

/* The main menu: the chalk logo on the left, the buttons in their usual places on the right. */
void draw_menu()
{
    ui_backdrop();
    ui_logo(110, 190);
    ui_button(850, 605, 300, 78, "New Game", UI_PRIMARY);
    ui_button(850, 470, 300, 78, "Load Game", UI_SECONDARY);
    ui_button(850, 345, 300, 78, "Leaderboard", UI_SECONDARY);
    ui_button(850, 218, 300, 78, "Help", UI_SECONDARY);
    ui_button(PHONE_BTN_X, PHONE_BTN_Y + 4, PHONE_BTN_W, 72, "Phone controls", UI_GHOST, 34);
    ui_button(1160, 20, 110, 50, "Exit", UI_GHOST, 28);
    char mine[32];
    if (session_total) snprintf(mine, sizeof mine, "My scores (%d)", session_total);
    else snprintf(mine, sizeof mine, "My scores");
    ui_button(MY_SCORES_X, MY_SCORES_Y, MY_SCORES_W, MY_SCORES_H, mine, UI_GHOST, 30);
    ui_text(110, 120, "Arrow keys to roll and jump  ·  mouse or touch for menus", 24, UI_MUTED, 1.0, UI_FONT_THIN);
}

/*
The arrow keys' effect on the ball, shared by the keyboard and the touch buttons.
*/
void move_ball(unsigned char key)
{
    switch (key)
    {
    case GLUT_KEY_RIGHT:
        if(touching_right && freeze_frame){
            v=10;
            x+=v;
            touching_right=0;
        }
        if (!freeze_frame ) {
        v = 10;
        x += v;
        if(scoreIncrease) score++;
        s++;
        if (s > 8) s %= 8;
        }

        break;

    case GLUT_KEY_LEFT:
        if(touching_left && freeze_frame){
            v=10;
            x-=v;
            touching_left=0;
        }
        if (!freeze_frame) {
        x -= 10;
        if(scoreIncrease) score--;
        s--;
        if (s < 1) s = 8;
        }
        break;
    case GLUT_KEY_UP:
        if (can_jump) {
            g = 100;
            j = 1;
            can_jump = 0;
        }
        j=1;
        break;
    default:
        break;
    }
}

/*
function iMouseClick() is called when the user presses/releases the mouse.
(mx, my) is the position where the mouse pointer is.
*/
void iMouseClick(int button, int state, int mx, int my)
{
    if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN)
    {
        if (entering_name) {                         // the on-screen keyboard
            int k = name_key_at(mx, my);
            if (k) iKeyPress((unsigned char)k);
            return;
        }
        // Screens that wait for a key also continue with a tap, so they work on a phone.
        if (pressed == 4 || pressed == 5 || pressed == 8 || pressed == 9) { pressed = 1; return; }
        if (pressed == 2 && level == 3 && scoreIncrease == 0) { c = 1; return; }
        if (pressed == 2 && !(mx > 560 && mx < 630 && my > 645 && my < 715)) {
            if (!touch_mode) {                       // first tap: show the buttons
                touch_mode = 1;
                if (!touch_tutorial_seen) touch_tutorial = 1;
                return;
            }
            if (touch_tutorial) {                    // a tap closes the tutorial card
                touch_tutorial = 0;
                touch_tutorial_seen = 1;
                return;
            }
            int b = touch_control_at(mx, my);
            if (freeze_frame) freeze_frame = 0;      // any tap continues, like 'f'
            if (b == TOUCH_LEFT)  touch_dir = (touch_dir == -1) ? 0 : -1;   // roll back; again = stop
            else if (b == TOUCH_RIGHT) touch_dir = (touch_dir == 1) ? 0 : 1; // roll forward; again = stop
            else move_ball(GLUT_KEY_UP);             // Jump, or a tap anywhere else
            return;
        }
        if (pressed == 1 && mx > PHONE_BTN_X && mx < PHONE_BTN_X + PHONE_BTN_W &&
            my > PHONE_BTN_Y && my < PHONE_BTN_Y + PHONE_BTN_H) {
            pressed = 8;                             // the phone controls guide
            return;
        }
        if(pressed ==1){
            if(mx> 850 && mx < 1150 && my > 595 && my <690) {
                health = 100;
                x = 0;
                level = 1;            // a new game starts at level 1, not where the last one ended
                y = floor_game;
                aa = true;            // and shows the "you finished" screen again at the end
                freeze_frame = 0;
                pressed = 2;
                score= 0;
                session_game_start();
                iInitializeSound();
                sound = iPlaySound("assets/sounds/bgmusic.wav",true);

            }
            if(mx> 850 && mx < 1150 && my > 460 && my < 555 ){
                aa = true;
                pressed = 3;
                session_game_start();
                sound = iPlaySound("assets/sounds/bgmusic.wav",true);
            }
            if(mx> 850 && mx < 1150 && my > 335 && my < 430){
                pressed = 4;
            }
            if(mx > MY_SCORES_X && mx < MY_SCORES_X + MY_SCORES_W && my > MY_SCORES_Y && my < MY_SCORES_Y + MY_SCORES_H){
                pressed = 9;
            }
            if(mx> 850 && mx < 1150 && my > 210 && my < 300){
                pressed = 5;
            }
            if(mx> 1160 && mx < 1275 && my > 20 && my < 70){
                exit(0);
            }
        }
        if(pressed == 2){
            if(mx> 560 && mx < 630 && my > 645 && my <715){
                if(soundOn) soundOn = 0;
                else soundOn = 1;
            }
        }

    }
}
/* Which touch button (if any) is at (mx, my). */
int touch_control_at(int mx, int my)
{
    int xs[] = {TOUCH_LEFT_X, TOUCH_RIGHT_X, TOUCH_JUMP_X};
    int ids[] = {TOUCH_LEFT, TOUCH_RIGHT, TOUCH_JUMP};
    for (int i = 0; i < 3; i++) {
        int dx = mx - xs[i], dy = my - TOUCH_Y;
        if (dx * dx + dy * dy <= (TOUCH_R + 12) * (TOUCH_R + 12)) return ids[i];
    }
    return TOUCH_NONE;
}

/* Timer: keeps the ball rolling while a touch direction is on, like a held arrow key. */
void touch_roll()
{
    if (pressed != 2 || !touch_mode || touch_dir == 0 || entering_name) return;
    move_ball(touch_dir > 0 ? GLUT_KEY_RIGHT : GLUT_KEY_LEFT);
}

/* One round touch button: 0 back, 1 forward, 2 jump. */
void draw_touch_button(int which, double x, double y, double r, int active)
{
    if (active) ui_color(UI_YELLOW, 0.92);                    // the direction it is rolling
    else        ui_color(UI_INK, 0.55);
    iFilledCircle(x, y, r);
    if (active) ui_color(UI_NAVY);
    else        ui_color(UI_WHITE, 0.95);
    double a = r * 0.42;
    if (which == 0) { double px[] = {x - a, x + a * 0.7, x + a * 0.7}, py[] = {y, y + a, y - a}; iFilledPolygon(px, py, 3); }
    if (which == 1) { double px[] = {x + a, x - a * 0.7, x - a * 0.7}, py[] = {y, y + a, y - a}; iFilledPolygon(px, py, 3); }
    if (which == 2) { double px[] = {x, x - a, x + a}, py[] = {y + a, y - a * 0.7, y - a * 0.7}; iFilledPolygon(px, py, 3); }
}

void draw_touch_controls()
{
    draw_touch_button(0, TOUCH_LEFT_X, TOUCH_Y, TOUCH_R, touch_dir == -1);
    draw_touch_button(1, TOUCH_RIGHT_X, TOUCH_Y, TOUCH_R, touch_dir == 1);
    draw_touch_button(2, TOUCH_JUMP_X, TOUCH_Y, TOUCH_R, 0);
    iSetColor(255, 255, 255);
    if (freeze_frame)
        iText(TOUCH_LEFT_X - 50, TOUCH_Y + TOUCH_R + 18, "Tap anywhere to continue", GLUT_BITMAP_HELVETICA_18);
}

/* The three explanation rows, shared by the tutorial card and the menu guide. */
void draw_touch_rows(double left, double top)
{
    draw_touch_button(1, left + 34, top, 30, 1);
    ui_text(left + 90, top - 14, "Front: keep rolling forward, tap again to stop", 32, UI_WHITE);
    draw_touch_button(0, left + 34, top - 85, 30, 0);
    ui_text(left + 90, top - 99, "Back: roll backward, tap again to stop", 32, UI_WHITE);
    draw_touch_button(2, left + 34, top - 170, 30, 0);
    ui_text(left + 90, top - 184, "Tap anywhere on the screen to jump", 32, UI_WHITE);
}

/* Shown over the level the first time touch controls appear. */
void draw_touch_tutorial()
{
    ui_card(250, 170, 780, 430, 0.96);
    ui_text_center(640, 535, "Phone controls", 52, UI_WHITE);
    draw_touch_rows(310, 470);
    ui_text_center(640, 200, "Tap anywhere to play", 30, UI_YELLOW);
    iSetColor(255, 255, 255);
}

/* The main menu's "Phone controls" screen. */
void phone_guide()
{
    ui_backdrop();
    ui_text(80, 610, "Phone controls", 64, UI_WHITE);
    ui_card(80, 110, 1120, 470);
    ui_text(120, 520, "Playing on a phone or tablet? Tap the screen during a level and these buttons appear:", 28, UI_WHITE, 1.0, UI_FONT_THIN);
    draw_touch_rows(140, 440);
    ui_text(120, 190, "If the ball gets stuck against a block, tap to continue.", 26, UI_MUTED, 1.0, UI_FONT_THIN);
    ui_text(120, 155, "With a keyboard, the arrow keys still work and the buttons hide.", 26, UI_MUTED, 1.0, UI_FONT_THIN);
    ui_text_center(640, 40, "Tap anywhere to go back", 26, UI_YELLOW);
    iSetColor(255, 255, 255);
}

/*
function iMouseMove() is called when the user moves the mouse.
(mx, my) is the position where the mouse pointer is.
*/
void iMouseMove(int mx, int my)
{
    ui_mouse_x = mx;   // for the buttons' hover effect
    ui_mouse_y = my;
    // place your codes here
}

void start_game(){
    // Room for the longest values plus the terminating '\0'. "Health: 100" alone is 12 bytes,
    // so the old 11-byte buffer overflowed and the score text got glued onto it.
    char hlth[32];
    char scr[32];
    snprintf(hlth, sizeof hlth, "Health: %d", health);
    snprintf(scr, sizeof scr, "Score: %d", score);
    if(health == 0){
        pressed = 6;
    }
    if(level == 1){
        scoreIncrease=1;
        ui_level_background(level, x);
        mute_function();
        Load_blocks(1,9,17,9,level1_upblock,level1_downblock,level1_sprite);
        sprintf(ball_sprite,"assets/images/sprites/tile00%d.png" , s);
        collision_upperblock(level1_upblock,9);
        collision_lowerblock(level1_downblock,17);
        spike(level1_sprite,9);
        char chp[100];
        sprintf(chp,"assets/images/sprites/finish/Fin%d.jpg" , r+1);
        r++;
        if(r > 3) r =0;
        ui_finish(1280-x+10030,77,r);
        if(y>=550) y = 550;
        iShowImage(x_ball, y, ball_sprite);
        draw_level_overlay();
        Finished(10030+720);
    }
    if(level == 2){
        scoreIncrease=1;
        ui_level_background(level, x);
        mute_function();
        Load_blocks(2,5,6,11,level2_upblock,level2_downblock,level2_sprite);
        Load_spider(4 , level2_spider);
        sprintf(ball_sprite,"assets/images/sprites/tile00%d.png" , s);
        collision_upperblock(level2_upblock,5);
        collision_lowerblock(level2_downblock,6);
        collision_spider(4,level2_spider);
        spike(level2_sprite,11);
        char chp[100];
        sprintf(chp,"assets/images/sprites/finish/Fin%d.jpg" , r+1);
        r++;
        if(r > 3) r =0;
        ui_finish(1280-x+9215,245,r);
        if(y>=550) y = 550;
        iShowImage(x_ball, y, ball_sprite);
        draw_level_overlay();
        Finished(9215+720);

    }
    if(level == 3){
        scoreIncrease=1;
        ui_level_background(level, x);
        mute_function();
        Load_blocks(3,4,17,16,level3_upblock,level3_downblock,level3_sprite);
        Load_spider(10, level3_spider);
        sprintf(ball_sprite,"assets/images/sprites/tile00%d.png" , s);
        collision_upperblock(level3_upblock,4);
        collision_lowerblock(level3_downblock,17);
        collision_spider(10,level3_spider);
        spike(level3_sprite,16);
        char chp[100];
        sprintf(chp,"assets/images/sprites/finish/Fin%d.jpg" , r+1);
        r++;
        if(r > 3) r =0;
        ui_finish(1280-x+11710,floor_game,r);
        if(y>=550) y = 550;
        iShowImage(x_ball, y, ball_sprite);
        draw_level_overlay();
        Finished(720+11710);

    }

}

void Load_blocks(int n,int n1,int n2,int n3,coordinates*upblocks,coordinates*downblocks , coordinates*spikes){
        for(int i = 0 ; i < n1 ; i++){
            if(x>upblocks[i].x1){
                char c[100];
                int u = upblocks[i].x1-x+1280;
                ui_block(u, upblocks[i].y1, upblocks[i].x2 - upblocks[i].x1, upblocks[i].y2 - upblocks[i].y1, 1);
            }

        }
        for(int i = 0 ; i < n2 ; i++){
            if(x>downblocks[i].x1){
                char c[100];
                ui_block(downblocks[i].x1-x+1280, downblocks[i].y1, downblocks[i].x2 - downblocks[i].x1, downblocks[i].y2 - downblocks[i].y1, 0);
            }

        }
        for(int i = 0 ; i < n3 ; i++){
            if(x>spikes[i].x1){
                char c[100];
                ui_spikes(spikes[i].x1-x+1280, spikes[i].y1, spikes[i].x2 - spikes[i].x1, spikes[i].y2 - spikes[i].y1);
            }

        }

}

void gameover() {
    session_game_end(END_GAME_OVER);
    iStopSound(sound);
    pressed = 7;
    entering_name = 1;
    player_name[0] = '\0';
    name_index = 0;
}



void help(){
    ui_backdrop();
    ui_text(80, 610, "How to play", 64, UI_WHITE);
    ui_card(80, 120, 700, 460);
    ui_text(115, 525, "Roll the ball to the flag at the end of each level.", 28, UI_WHITE, 1.0, UI_FONT_THIN);
    ui_text(115, 490, "The levels get harder as you go.", 28, UI_WHITE, 1.0, UI_FONT_THIN);
    ui_text(115, 425, "CONTROLS", 24, UI_YELLOW);
    ui_text(115, 390, "Right / Left arrow    roll right / left", 28, UI_WHITE, 1.0, UI_FONT_THIN);
    ui_text(115, 355, "Up arrow    jump", 28, UI_WHITE, 1.0, UI_FONT_THIN);
    ui_text(115, 320, "End    save and quit  ·  Home    back to the menu", 28, UI_WHITE, 1.0, UI_FONT_THIN);
    ui_text(115, 255, "AVOID", 24, UI_PINK);
    ui_text(115, 220, "Spikes, falling, and spiders", 28, UI_WHITE, 1.0, UI_FONT_THIN);
    ui_text(115, 160, "Every step forward scores a point.", 28, UI_MUTED, 1.0, UI_FONT_THIN);
    ui_logo(760, 235);
    ui_text_center(1007, 165, "Made by Ahmad Taquie Abir", 26, UI_MUTED, 1.0, UI_FONT_THIN);
    ui_text_center(1007, 130, "& Raian Rashid Mayel", 26, UI_MUTED, 1.0, UI_FONT_THIN);
    ui_text_center(640, 40, "Tap, or press Home, to go back", 26, UI_YELLOW);
}

void jump(){
    if (j) {
        freeze_frame = 0;
        y = y + g;
        g -= 35;
    }
    if (y <= floor_game) {
        y = floor_game;
        g = 150;
        j = 0;
        freeze_frame = 0;
    }
}

void collision_upperblock(coordinates*upblock,int n) {
    for (int i = 0; i < n; i++) {
        int blockLeft = upblock[i].x1 - x + 1280;
        int blockRight = upblock[i].x2 - x + 1280;
        int blockBottom = upblock[i].y1;
        int blockTop = upblock[i].y2;
        int ballLeft = x_ball;
        int ballRight = x_ball + BALL_WIDTH;
        int ballBottom = y;
        int ballTop = y + BALL_HEIGHT;

        if (g > 0 &&
            ballRight > blockLeft && ballLeft < blockRight &&
            ballTop >= blockBottom && ballBottom < blockBottom)
        {
            y = blockBottom - BALL_HEIGHT;
            g = -g;
            return;
        }
        if (ballRight >= blockLeft && ballLeft < blockLeft &&
            ballTop > blockBottom && ballBottom < blockTop) {
            x_ball = blockLeft - BALL_WIDTH - 1;
            freeze_frame = 1;
            return;
        }
        if (ballLeft <= blockRight && ballRight > blockRight &&
            ballTop > blockBottom && ballBottom < blockTop) {
            x_ball = blockRight + 1;
            freeze_frame = 1;
            return;
        }
    }
}

void collision_lowerblock(coordinates*downblock,int n) {
    int on_block = 0;
    for (int i = 0; i < n; i++) {
        int blockLeft   = downblock[i].x1 - x + 1280;
        int blockRight  = downblock[i].x2 - x + 1280;
        int blockTop    = downblock[i].y2;
        int blockBottom = downblock[i].y1;
        int ballLeft    = x_ball;
        int ballRight   = x_ball + BALL_WIDTH;
        int ballBottom  = y;
        int ballTop     = y + BALL_HEIGHT;

        if (ballRight > blockLeft && ballLeft < blockRight-20 &&
            ballBottom <= blockTop && ballBottom + abs(g) >= blockTop && g < 0) {
            y = blockTop;
            j = 0;
            on_block = 1;
            can_jump = 1;

        }
        if (!on_block && ballLeft <= blockRight+10 && ballRight > blockRight &&
            ballTop > blockBottom-10 && ballBottom < blockTop-25) {
            touching_right=1;
            freeze_frame = 1;

        }
        if (!on_block && ballRight >= blockLeft+10 && ballLeft < blockLeft &&
            ballTop > blockBottom-10 && ballBottom < blockTop-45) {
            touching_left=1;
            freeze_frame = 1;
        }
        if (g > 0 &&
            ballRight > blockLeft+20 && ballLeft < blockRight &&
            ballTop >= blockBottom && ballBottom < blockBottom)
        {
            if(blockBottom<80) y = blockBottom;
            else y = blockBottom - BALL_HEIGHT;
            g = -g;
            return;
        }
    }
    if (!on_block && y > floor_game) {
        j = 1;
        can_jump = 0;
    }
}

void collision_spider(int n2,coordinates*ptr){
    for(int i = 0 ; i < n2 ; i++){
        int spLeft   = ptr[i].x1 - x + 1280;
        int spRight  = ptr[i].x2 - x + 1280;
        int spTop    = sp_y + 190;
        int spBottom = sp_y;
        int ballLeft    = x_ball;
        int ballRight   = x_ball + BALL_WIDTH;
        int ballBottom  = y;
        int ballTop     = y + BALL_HEIGHT;
        if(ballRight>spLeft && ballLeft<spRight && ballBottom<spTop && ballTop>spBottom) touching_sp=1;
    }


}

void healthReduce(){
    if(touching_spike || touching_sp){
        health-=10;
        touching_spike=0;
        touching_sp=0;
    }
}

void spike(coordinates*spikes,int n){
    for (int i = 0; i < n; i++){
        int spikeLeft = spikes[i].x1-x+1280;
        int spikeRight = spikes[i].x2-x+1280;
        int spikeTop = spikes[i].y2;
        int ballLeft    = x_ball;
        int ballRight   = x_ball + BALL_WIDTH;
        int ballBottom  = y;
        if(((ballLeft>spikeLeft && ballLeft<spikeRight) || (ballRight>spikeLeft && ballRight<spikeRight) )&& ballBottom < spikeTop){
            touching_spike = 1;
        }
        else if(spikeLeft>ballLeft && spikeRight<ballRight && ballBottom < spikeTop){
            touching_spike = 1;
        }
    }

}

void Finished(int y1) {
    if (x > y1) {
        scoreIncrease=0;
        if (level < 3) {
            x = 0;
            y = floor_game;
            health = 100;
            level++;
        }
        else if (level == 3) {
            session_game_end(END_FINISHED);
            Take_name();
            show_score(aa);
        }
    }
}


void show_score(bool f){
    if(f){
        ui_backdrop();
        ui_logo(393, 300);
        ui_text_center(640, 225, "You finished all three levels!", 56, UI_WHITE);
        char scored[100];
        sprintf(scored,"Score  %d",score);
        ui_pill_center(640, 130, scored, 44, UI_PINK, UI_WHITE, 1.0);
        ui_text_center(640, 50, "Tap, or press C, to continue", 26, UI_YELLOW);
    }
    if(c && f){
        aa = false;
        //pressed =1;
        entering_name=1;
        c=0;
    }


}

void Load_spider(int n1,coordinates*ptr){
    for(int i = 0 ; i < n1 ; i++){
        if(x>ptr[i].x1){
            char c[100];
            int u = ptr[i].x1-x+1280;
            sprintf(c,"assets/images/sprites/spider/sp.png");
            if(i > 6) sprintf(c,"assets/images/sprites/spider/boss.png");
            iShowImage(u,sp_y,c);
        }
    }


}

void update_spider(){
    sp_y += direction * sp_speed;
    if (sp_y <= 80 || sp_y+190 >= 620) {
        direction *= -1;
    }

}

void load_game(){
    FILE * fp = fopen("saved.txt" , "r");
    fscanf(fp , "%d %d %d %d %d" , &level , &x , &y ,&health,&score);
    fclose(fp);
    pressed = 2;
}

void update_saved(){
    FILE*ofp = fopen("saved.txt" , "w");
    fprintf(ofp , "%d %d %d %d %d" , level,x,y,health,score);
    fclose(ofp);
}
int save_to_leaderboard(const char *name, int score) {
    char lines[21][100];
    int scores[21];
    int counter = 0;

    FILE *fp = fopen("leaderboard.txt", "r");
    if (fp != NULL) {
        while (counter < 20 && fgets(lines[counter], sizeof lines[counter], fp) != NULL) {
            char tempName[50];
            int tempScore;
            if (sscanf(lines[counter], "%49s %d", tempName, &tempScore) == 2) {
                scores[counter] = tempScore;
            } else {
                scores[counter] = 0;
            }
            counter++;
        }
        fclose(fp);
    }
    int highestExistingScore = -1;
    for (int i = 0; i < counter; i++) {
        char tempName[50];
        int tempScore;
        if (sscanf(lines[i], "%49s %d", tempName, &tempScore) == 2) {
            if (strcmp(tempName, (name && *name) ? name : "PLAYER") == 0) {
                highestExistingScore = tempScore;
            }
        }
    }
    if (highestExistingScore == -1 || score > highestExistingScore) {
        if (counter < 5 || score > scores[4]) {
            if (counter < 21) {
                snprintf(lines[counter], sizeof lines[counter], "%s %d\n",
                         (name && *name) ? name : "PLAYER", score);
                scores[counter] = score;
                counter++;
            }
            for (int i = 0; i < counter - 1; i++) {
                for (int j = i + 1; j < counter; j++) {
                    if (scores[j] > scores[i]) {
                        int tmpScore = scores[i];
                        scores[i] = scores[j];
                        scores[j] = tmpScore;

                        char tmpLine[100];
                        strcpy(tmpLine, lines[i]);
                        strcpy(lines[i], lines[j]);
                        strcpy(lines[j], tmpLine);
                    }
                }
            }
            fp = fopen("leaderboard.txt", "w");
            if (!fp) {
                perror("leaderboard.txt");
                return 1;
            }
            int written = 0, lastScore = -1;
            for (int i = 0; i < counter && written < 5; i++) {
                if (scores[i] != lastScore) {
                    fputs(lines[i], fp);
                    lastScore = scores[i];
                    written++;
                }
            }
            fclose(fp);
        }
    }
    return 0;
}


void load_leaderboard() {
    FILE *fp = fopen("leaderboard.txt", "r");
    leaderboard_count = 0;
    if (fp != NULL) {
        int lastScore = -1;
        while (leaderboard_count < 5 &&
               fgets(leaderboard_lines[leaderboard_count], sizeof leaderboard_lines[leaderboard_count], fp) != NULL) {
            int currentScore;
            char tempName[50];
            if (sscanf(leaderboard_lines[leaderboard_count], "%49s %d", tempName, &currentScore) == 2) {
                leaderboard_lines[leaderboard_count][strcspn(leaderboard_lines[leaderboard_count], "\r\n")] = '\0';
                if (currentScore != lastScore) {
                    lastScore = currentScore;
                    leaderboard_count++;
                }
            }
        }
        fclose(fp);
    }
}

void show_leaderboard_on_screen() {
    ui_backdrop();
    ui_text_center(640, 610, "Leaderboard", 64, UI_WHITE);
    ui_card(290, 110, 700, 470);
    UiColor medal[3] = {UI_YELLOW, {205, 214, 232}, {222, 150, 98}};
    int display_count = (leaderboard_count < 5) ? leaderboard_count : 5;
    if (display_count == 0)
        ui_text_center(640, 330, "No scores yet. Be the first!", 34, UI_MUTED);
    for (int i = 0; i < display_count; i++) {
        int scoren;
        char tempo[100];
        sscanf(leaderboard_lines[i] , "%s %d" , tempo , &scoren);
        char scre[100];
        sprintf(scre,"%d",scoren);
        double rowy = 495 - i * 84;
        ui_color(UI_NAVY, 0.6);
        ui_rrect(320, rowy - 18, 640, 68, 20);
        ui_color(i < 3 ? medal[i] : UI_NAVY_2);
        iFilledCircle(362, rowy + 16, 24, 30);
        char rank[4];
        sprintf(rank, "%d", i + 1);
        ui_text_center(362, rowy + 3, rank, 30, i < 3 ? UI_NAVY : UI_WHITE);
        ui_text(410, rowy + 1, tempo, 36, UI_WHITE);
        ui_text_right(930, rowy + 1, scre, 36, UI_YELLOW);
    }
    ui_text_center(640, 40, "Tap, or press C, to go back", 26, UI_YELLOW);
}

void leaderboard() {
    load_leaderboard();
    show_leaderboard_on_screen();
}

void Take_name(){
    ui_backdrop();
    ui_text_center(640, 640, "Enter your name", 50, UI_WHITE);
    char sc[40];
    sprintf(sc, "Score  %d", score);
    ui_text_center(640, 596, sc, 30, UI_YELLOW);
    ui_color(UI_WHITE);
    ui_rrect(240, 300, 800, 110, 24);
    const char *shown = name_index ? player_name : "Your surname";
    ui_text(280, 330, shown, 64, name_index ? UI_NAVY : UI_MUTED);
    if (name_index && (glutGet(GLUT_ELAPSED_TIME) / 500) % 2) {           // a blinking caret
        ui_color(UI_PINK);
        iFilledRectangle(286 + iTextWidth(player_name, UI_FONT, 64), 326, 5, 62);
    }
    ui_text_center(640, 258, "Type it, or tap the keys. ENTER or DONE saves.", 22, UI_MUTED, 1.0, UI_FONT_THIN);
    draw_name_keyboard();
}

/* The on-screen keyboard on the name screen, so a phone can enter a name too. */
const char *NAME_ROWS[] = {"QWERTYUIOP", "ASDFGHJKL", "ZXCVBNM"};
const int KEY_W = 78, KEY_H = 46, KEY_GAP = 8, KEY_X0 = 214;
const int KEY_ROW_Y[] = {180, 126, 72, 18};

/* Fills in the rectangle of key i in row r; returns the character it types. */
static int name_key_rect(int r, int i, int *x, int *y, int *w)
{
    *y = KEY_ROW_Y[r];
    *w = KEY_W;
    if (r < 3) {
        int len = (int)strlen(NAME_ROWS[r]);
        if (i < len) { *x = KEY_X0 + r * 43 + i * (KEY_W + KEY_GAP); return NAME_ROWS[r][i]; }
        if (r == 2 && i == len) {                               // backspace, two keys wide
            *x = KEY_X0 + r * 43 + len * (KEY_W + KEY_GAP); *w = 2 * KEY_W + KEY_GAP; return '\b';
        }
        return 0;
    }
    if (i == 0) { *x = KEY_X0 + 129; *w = 4 * KEY_W + 3 * KEY_GAP; return ' '; }            // space
    if (i == 1) { *x = KEY_X0 + 129 + 4 * (KEY_W + KEY_GAP); *w = 3 * KEY_W + 2 * KEY_GAP; return '\r'; } // done
    return 0;
}

int name_key_at(int mx, int my)
{
    for (int r = 0; r < 4; r++)
        for (int i = 0; i < 11; i++) {
            int x, y, w, k = name_key_rect(r, i, &x, &y, &w);
            if (k && mx >= x && mx <= x + w && my >= y && my <= y + KEY_H) {
                // Letters: a capital first, then small ones, so a tapped name reads naturally.
                if (k >= 'A' && k <= 'Z' && name_index > 0) k = k - 'A' + 'a';
                return k;
            }
        }
    return 0;
}

void draw_name_keyboard()
{
    for (int r = 0; r < 4; r++)
        for (int i = 0; i < 11; i++) {
            int x, y, w, k = name_key_rect(r, i, &x, &y, &w);
            if (!k) continue;
            int hot = ui_hover(x, y, w, KEY_H);
            ui_color(k == '\r' ? UI_PINK : k == '\b' ? UI_NAVY_2 : hot ? UI_YELLOW : UI_WHITE);
            ui_rrect(x, y, w, KEY_H, 10);
            UiColor ink = (k == '\r' || k == '\b') ? UI_WHITE : UI_NAVY;
            const char *label = k == '\b' ? "DEL" : k == ' ' ? "SPACE" : k == '\r' ? "DONE" : NULL;
            char one[2] = {(char)k, 0};
            if (!label) label = one;
            ui_text_center(x + w / 2, y + 12, label, 26, ink);
        }
    iSetColor(255, 255, 255);
}

void mute_function(){
    // The HUD draws the toggle (ui_hud); this keeps the music in step with it.
    if(soundOn) iResumeSound(sound);
    else iPauseSound(sound);
}



