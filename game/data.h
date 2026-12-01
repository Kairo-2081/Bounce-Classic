/*
 * data.h: everything the game remembers between runs, kept in the data/ folder.
 *
 *   data/progress.txt     the highest level unlocked, then the best score for each level
 *   data/save.txt         a game in progress: level, balls left and score when the level began
 *   data/leaderboard.txt  the ten best finished games, one "score name" per line
 *   data/settings.txt     sound on or off
 *
 * Version 1's files (leaderboard.txt, saved.txt and saves/names.txt in the top folder) are left
 * exactly as they are and never read or written.
 */
#pragma once
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#ifdef _WIN32
#include <direct.h>
#define DATA_MKDIR(p) _mkdir(p)
#else
#include <sys/stat.h>
#define DATA_MKDIR(p) mkdir(p, 0755)
#endif

const int LEVEL_COUNT = 80;
const int BOARD_MAX = 10;

struct BoardEntry { char name[40]; int score; int level; };

struct GameData {
    int unlocked = 1;               // levels 1..unlocked can be picked
    int best[LEVEL_COUNT + 1] = {0};
    int hasSave = 0, saveLevel = 1, saveLives = 3, saveScore = 0;
    BoardEntry board[BOARD_MAX];
    int boardCount = 0;
    int sound = 1;
};

GameData gdata;

static void data_dir() { DATA_MKDIR("data"); }

void data_load()
{
    FILE *fp = fopen("data/progress.txt", "r");
    if (fp) {
        char key[32];
        while (fscanf(fp, "%31s", key) == 1) {
            if (!strcmp(key, "unlocked")) fscanf(fp, "%d", &gdata.unlocked);
            else if (!strcmp(key, "best")) {
                int l, s;
                if (fscanf(fp, "%d %d", &l, &s) == 2 && l >= 1 && l <= LEVEL_COUNT) gdata.best[l] = s;
            }
        }
        fclose(fp);
    }
    if (gdata.unlocked < 1) gdata.unlocked = 1;
    if (gdata.unlocked > LEVEL_COUNT) gdata.unlocked = LEVEL_COUNT;

    gdata.hasSave = 0;
    fp = fopen("data/save.txt", "r");
    if (fp) {
        if (fscanf(fp, "%d %d %d", &gdata.saveLevel, &gdata.saveLives, &gdata.saveScore) == 3 &&
            gdata.saveLevel >= 1 && gdata.saveLevel <= LEVEL_COUNT && gdata.saveLives > 0)
            gdata.hasSave = 1;
        fclose(fp);
    }

    gdata.boardCount = 0;
    fp = fopen("data/leaderboard.txt", "r");
    if (fp) {
        char line[128];
        while (gdata.boardCount < BOARD_MAX && fgets(line, sizeof line, fp)) {
            BoardEntry e = {};
            int n = 0;
            if (sscanf(line, "%d %d %n", &e.score, &e.level, &n) >= 2 && n > 0) {
                strncpy(e.name, line + n, sizeof e.name - 1);
                size_t k = strlen(e.name);
                while (k && (e.name[k - 1] == '\n' || e.name[k - 1] == '\r')) e.name[--k] = 0;
                gdata.board[gdata.boardCount++] = e;
            }
        }
        fclose(fp);
    }

    fp = fopen("data/settings.txt", "r");
    if (fp) {
        char key[32];
        int v;
        while (fscanf(fp, "%31s %d", key, &v) == 2)
            if (!strcmp(key, "sound")) gdata.sound = v ? 1 : 0;
        fclose(fp);
    }
}

void data_save_progress()
{
    data_dir();
    FILE *fp = fopen("data/progress.txt", "w");
    if (!fp) return;
    fprintf(fp, "unlocked %d\n", gdata.unlocked);
    for (int l = 1; l <= LEVEL_COUNT; l++)
        if (gdata.best[l]) fprintf(fp, "best %d %d\n", l, gdata.best[l]);
    fclose(fp);
}

void data_save_game(int level, int lives, int score)
{
    data_dir();
    FILE *fp = fopen("data/save.txt", "w");
    if (!fp) return;
    fprintf(fp, "%d %d %d\n", level, lives, score);
    fclose(fp);
    gdata.hasSave = 1; gdata.saveLevel = level; gdata.saveLives = lives; gdata.saveScore = score;
}

void data_clear_game()
{
    data_dir();
    FILE *fp = fopen("data/save.txt", "w");
    if (fp) fclose(fp);
    gdata.hasSave = 0;
}

void data_save_settings()
{
    data_dir();
    FILE *fp = fopen("data/settings.txt", "w");
    if (!fp) return;
    fprintf(fp, "sound %d\n", gdata.sound);
    fclose(fp);
}

/* Would this score make the top ten? */
int data_board_qualifies(int score)
{
    if (score <= 0) return 0;
    return gdata.boardCount < BOARD_MAX || score > gdata.board[gdata.boardCount - 1].score;
}

/* Adds a finished game; returns its place (1-based) or 0 if it didn't make the list. */
int data_board_add(const char *name, int score, int level)
{
    if (!data_board_qualifies(score)) return 0;
    BoardEntry e = {};
    strncpy(e.name, name, sizeof e.name - 1);
    e.score = score; e.level = level;
    int pos = gdata.boardCount;
    while (pos > 0 && gdata.board[pos - 1].score < score) pos--;
    if (gdata.boardCount < BOARD_MAX) gdata.boardCount++;
    for (int i = gdata.boardCount - 1; i > pos; i--) gdata.board[i] = gdata.board[i - 1];
    gdata.board[pos] = e;
    data_dir();
    FILE *fp = fopen("data/leaderboard.txt", "w");
    if (fp) {
        for (int i = 0; i < gdata.boardCount; i++)
            fprintf(fp, "%d %d %s\n", gdata.board[i].score, gdata.board[i].level, gdata.board[i].name);
        fclose(fp);
    }
    return pos + 1;
}
