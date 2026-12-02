/*
 * tournament.c - the tournament scoreboard between rounds.
 *
 * A tournament plays all five levels in one of ten preset orders. Each level
 * win (or tie) counts for a player; the first to 3 wins the tournament.
 * tournament() is called at the start and after every round: it shows the
 * score and returns the next level to play, or SCENE_TITLE when it is over.
 */

#include <stdio.h>

#include "../../data/gfx.h"
#include "../game.h"
#include "../hud.h"

/* 64x64 sprite tiles in tournamentSpriteTiles. */
#define LAPIS_IDLE_TILE 0
#define RUBY_IDLE_TILE 128
#define LAPIS_LOSE_TILE 256
#define RUBY_LOSE_TILE 384
#define LAPIS_WIN_TILE 512
#define RUBY_WIN_TILE 640

#define WINS_NEEDED 3
#define ROUND_OVER 6   /* tournamentRound value for the final results */

static const unsigned int tournamentOrderTable[10][LEVEL_COUNT] = {
    {1, 5, 3, 2, 4}, {2, 3, 1, 4, 5}, {3, 5, 2, 1, 4}, {4, 1, 5, 2, 3}, {5, 3, 4, 1, 2},
    {1, 4, 5, 2, 3}, {2, 4, 3, 1, 5}, {3, 4, 5, 1, 2}, {4, 5, 2, 1, 3}, {5, 2, 1, 4, 3},
};

/* This screen uses plain (unshadowed) fonts. */
static const FontSetup tournamentFonts[3] = {
    FONT_SETUP(FONT_BLUE_BLUE, COLOR_BLUE, 0, FONT_REGULAR),
    FONT_SETUP(FONT_RED_RED, COLOR_RED, 0, FONT_REGULAR),
    FONT_SETUP(FONT_BLACK, COLOR_BLACK, 0, FONT_REGULAR),
};

static void wait_frames(unsigned int count)
{
    for (unsigned int i = 0; i < count; ++i) VBlankIntrWait();
}

int tournament(void)
{
    keys_reset();

    /* After a round: let the result sink in first. */
    if (tournamentRound > 0) wait_frames(150);

    SBB_CLEAR(31);
    oam_init(oamBuffer, 128);
    memcpy32(pal_bg_mem, titleScreenBackgroundPal, titleScreenBackgroundPalLen / 4);
    REG_BG1CNT = BG_CBB(0) | BG_SBB(1) | BG_8BPP | BG_REG_32x32;

    VBlankIntrWait();
    memcpy32(pal_obj_mem, tournamentSpritePal, tournamentSpritePalLen / 4);
    VBlankIntrWait();
    memcpy32(&tile8_mem[4][0], tournamentSpriteTiles, tournamentSpriteTilesLen / 4);

    hud_load_fonts(tournamentFonts, 3);

    if (tournamentRound == 0) tournamentOrder = tournamentOrderTable[getRan(1234) % 10];

    if (lapisTournamentScore == WINS_NEEDED || rubyTournamentScore == WINS_NEEDED) tournamentRound = ROUND_OVER;
    else ++tournamentRound;
    bool over = (tournamentRound == ROUND_OVER);

    unsigned int y = 164;
    OBJ_ATTR *lapis = &oamBuffer[0];
    lapis->attr0 = ATTR0_8BPP + y;
    lapis->attr1 = OBJ_64 + 36;
    lapis->attr2 = over ? (lapisTournamentScore == WINS_NEEDED ? LAPIS_WIN_TILE : LAPIS_LOSE_TILE) : LAPIS_IDLE_TILE;
    OBJ_ATTR *ruby = &oamBuffer[1];
    ruby->attr0 = ATTR0_8BPP + y;
    ruby->attr1 = OBJ_64 + 140;
    ruby->attr2 = over ? (rubyTournamentScore == WINS_NEEDED ? RUBY_WIN_TILE : RUBY_LOSE_TILE) : RUBY_IDLE_TILE;

    if (tournamentRound > 0) wait_frames(20);

    for (unsigned int i = 0; i < 200; ++i) {
        VBlankIntrWait();
        if (i < 21) {
            /* Slide both players up. */
            y -= 4;
            lapis->attr0 = ATTR0_8BPP + y;
            ruby->attr0 = ATTR0_8BPP + y;
            oam_copy(oam_mem, oamBuffer, 128);
        }
        if (i == 21) {
            se_puts(80, 16, "TOURNAMENT", FONT_BLACK);
            siprintf(hudStrings[LAPIS], "%d/3", lapisTournamentScore);
            siprintf(hudStrings[RUBY], "%d/3", rubyTournamentScore);
            se_puts(56, 80, hudStrings[LAPIS], FONT_BLUE_BLUE);
            se_puts(160, 80, hudStrings[RUBY], FONT_RED_RED);
            if (over) {
                if (lapisTournamentScore > rubyTournamentScore) se_puts(88, 48, "L WINS!!", FONT_BLUE_BLUE);
                else if (rubyTournamentScore > lapisTournamentScore) se_puts(88, 48, "R WINS!!", FONT_RED_RED);
                else se_puts(104, 48, "TIE!", FONT_BLACK);
            }
        }
    }

    if (!over) return tournamentOrder[tournamentRound - 1];

    tournamentRound = 0;
    lapisTournamentScore = 0;
    rubyTournamentScore = 0;
    return SCENE_TITLE;
}
