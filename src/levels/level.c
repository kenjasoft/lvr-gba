/*
 * level.c - the parts every minigame shares.
 */

#include <stdio.h>

#include "level.h"

/* Podium positions for the end sequence. */
#define PODIUM_LAPIS_X 60
#define PODIUM_RUBY_X 164
#define PODIUM_Y 64

void level_load(const LevelGraphics *gfx, const FontSetup *fonts, int fontCount)
{
    keys_reset();
    REG_BG1HOFS = 0;
    SBB_CLEAR(31);
    SBB_CLEAR(2);
    CBB_CLEAR(1);
    oam_init(oamBuffer, 128);

    VBlankIntrWait();
    memcpy32(&tile8_mem[1][0], gfx->bgTiles, gfx->bgTilesLen / 4);
    memcpy32(&se_mem[2][0], gfx->bgMap, gfx->bgMapLen / 4);
    VBlankIntrWait();
    memcpy32(pal_obj_mem, gfx->objPal, gfx->objPalLen / 4);
    memcpy32(&tile8_mem[4][0], gfx->objTiles, gfx->objTilesLen / 4);
    memcpy32(pal_bg_mem, gfx->bgPal, gfx->bgPalLen / 4);

    REG_DISPCNT = DCNT_MODE0 | DCNT_BG0 | DCNT_BG1 | DCNT_OBJ | DCNT_OBJ_1D;
    REG_BG1CNT = BG_CBB(1) | BG_SBB(2) | BG_8BPP | BG_REG_64x32;

    /* The fonts overwrite part of the BG palette just loaded. */
    hud_load_fonts(fonts, fontCount);
}

/* The clock's start value; "START!" shows on its first tick. */
static unsigned int clockStart;

void level_start(unsigned int seconds)
{
    clockStart = seconds;
    frame = 0;
    timer = seconds;
    screenX = 0;
    startJingleTimer = 25;
    endJingleTimer = 0;
    keyEnable = false;
    levelEnd = false;
}

bool level_scrolled_in(void)
{
    if (screenX < SCROLL_END) {
        screenX += 8;
        REG_BG1HOFS = screenX;
        return false;
    }
    return true;
}

void level_tick_clock(int clockY, int startY, u16 startFont)
{
    if (timer > 0 && (frame & 63) == 0) {
        --timer;
        se_clrs(112, clockY, hudStrings[HUD_TIMER], FONT_WHITE_BLACK);
        siprintf(hudStrings[HUD_TIMER], "%02d", timer);
        se_puts(112, clockY, hudStrings[HUD_TIMER], FONT_WHITE_BLACK);

        if (timer == clockStart - 1) se_puts(96, startY, "START!", startFont);
        else se_clrs(96, startY, "START!", startFont);
    }
}

void level_stop_clock(int clockY, int startY, u16 startFont)
{
    timer = 0;
    se_clrs(112, clockY, hudStrings[HUD_TIMER], FONT_WHITE_BLACK);
    siprintf(hudStrings[HUD_TIMER], "%02d", 0);
    se_puts(112, clockY, hudStrings[HUD_TIMER], FONT_WHITE_BLACK);
    se_clrs(96, startY, "START!", startFont);
}

static void step_toward(int *value, int target)
{
    if (*value > target) --*value;
    else if (*value < target) ++*value;
}

void endSequence(unsigned int level)
{
    Player *lapis = &players[LAPIS];
    Player *ruby = &players[RUBY];

    /* A tie counts as a win for both. */
    lapis->startFrame = (lapis->score >= ruby->score ? LAPIS_WIN : LAPIS_LOSE);
    ruby->startFrame = (ruby->score >= lapis->score ? RUBY_WIN : RUBY_LOSE);

    step_toward(&lapis->x, PODIUM_LAPIS_X);
    step_toward(&ruby->x, PODIUM_RUBY_X);
    for (unsigned int i = 0; i <= 1; ++i) {
        players[i].facing = (i == LAPIS ? FACING_RIGHT : FACING_LEFT);
        step_toward(&players[i].y, PODIUM_Y);
        players[i].objAttr->attr0 = ATTR0_8BPP + players[i].y;
        players[i].objAttr->attr1 = (players[i].facing == FACING_LEFT ? OBJ_16 : OBJ_16_FLIPPED) + players[i].x;
        players[i].objAttr->attr2 = players[i].startFrame;
    }

    if (lapis->x == PODIUM_LAPIS_X && ruby->x == PODIUM_RUBY_X && lapis->y == PODIUM_Y && ruby->y == PODIUM_Y) {
        int textY = (level == 2 ? 48 : (level == 5 ? 40 : 64));
        if (lapis->startFrame == LAPIS_WIN && ruby->startFrame == RUBY_WIN)
            se_puts(104, textY, "TIE!", level == 1 ? FONT_BLACK_WHITE : FONT_WHITE_BLACK);
        else if (lapis->startFrame == LAPIS_WIN)
            se_puts(88, textY, "L WINS!!", FONT_BLUE_ORANGE);
        else
            se_puts(88, textY, "R WINS!!", FONT_RED_GREEN);

        if (tournamentRound > 0) {
            if (lapis->score >= ruby->score) ++lapisTournamentScore;
            if (ruby->score >= lapis->score) ++rubyTournamentScore;
        }
        endJingleTimer = 25;
        levelEnd = true;
    }
}

int level_finish(int level)
{
    return tournamentRound > 0 ? tournament() : playAgain(level);
}

int runLevel(int level)
{
    switch (level) {
        case SCENE_FRUIT_FALLS: return level1();
        case SCENE_SLEEP_SNEAK: return level2();
        case SCENE_JEWEL_JAUNT: return level3();
        case SCENE_RAFT_RUMBLE: return level4();
        case SCENE_TOME_TOSSER: return level5();
    }
    return SCENE_TITLE;
}
