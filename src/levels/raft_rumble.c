/*
 * raft_rumble.c - level 4, RAFT RUMBLE.
 *
 * Both players stand on a raft. Mash your button to step toward the middle;
 * when the two meet, both bounce back. Fall off an edge and you lose. The
 * raft shrinks twice: the outer boards shake when the clock shows 24 and
 * sink at 23; the inner boards do the same at 12 and 11.
 */

#include <stdio.h>

#include "../../data/gfx.h"
#include "level.h"

#define LIGHT_TOP_LEFT_BOARD (LEVEL_TILES + 0)
#define LIGHT_MIDDLE_BOARD (LEVEL_TILES + 8)
#define LIGHT_BOTTOM_LEFT_BOARD (LEVEL_TILES + 16)
#define DARK_TOP_LEFT_BOARD (LEVEL_TILES + 24)
#define DARK_MIDDLE_BOARD (LEVEL_TILES + 32)
#define DARK_BOTTOM_LEFT_BOARD (LEVEL_TILES + 40)
#define DARK_TOP_RIGHT_BOARD (LEVEL_TILES + 48)
#define DARK_BOTTOM_RIGHT_BOARD (LEVEL_TILES + 56)
#define LIGHT_TOP_RIGHT_BOARD (LEVEL_TILES + 64)
#define LIGHT_BOTTOM_RIGHT_BOARD (LEVEL_TILES + 72)
#define CLOUD (LEVEL_TILES + 80)

#define BOARD_COUNT 12
#define CLOUD_COUNT 9
#define BOARD_OBJ 2
#define CLOUD_OBJ 14

#define RAFT_Y 112     /* players' y on the raft */
#define SINK_Y 176     /* a falling player is out at this y */
#define CLOCK_Y 24

typedef struct {
    OBJ_ATTR *objAttr;
    unsigned int startFrame;
    unsigned int originY;
    unsigned int x;
    unsigned int y;
} Board;

static const LevelGraphics graphics = {
    level4BackgroundTiles, level4BackgroundTilesLen,
    level4BackgroundMap, level4BackgroundMapLen,
    level4BackgroundPal, level4BackgroundPalLen,
    level4SpriteTiles, level4SpriteTilesLen,
    level4SpritePal, level4SpritePalLen,
};

/* Like levelFonts, without BLACK_WHITE. */
static const FontSetup fonts[3] = {
    FONT_SETUP(FONT_BLUE_ORANGE, COLOR_BLUE, COLOR_ORANGE, FONT_SHADOW),
    FONT_SETUP(FONT_RED_GREEN, COLOR_RED, COLOR_GREEN, FONT_SHADOW),
    FONT_SETUP(FONT_WHITE_BLACK, COLOR_WHITE, COLOR_BLACK, FONT_SHADOW),
};

static void initBoard(Board *board, OBJ_ATTR *objAttr, unsigned int x, unsigned int y, unsigned int startFrame)
{
    board->objAttr = objAttr;
    board->startFrame = startFrame;
    board->x = x;
    board->originY = board->y = y;
}

/* Shake a board for a second, then let it sink. */
static void sink_board(Board *board, unsigned int shakeTime)
{
    if (timer == shakeTime) {
        if ((frame & 3) == 0) board->y = (board->y >= board->originY ? board->originY - 2 : board->originY + 2);
    } else if (timer == shakeTime - 1 && board->y < 160) {
        ++board->y;
    }
}

static void updateBoard(Board *board)
{
    switch (board->startFrame) {
        case LIGHT_TOP_LEFT_BOARD:
        case LIGHT_MIDDLE_BOARD:
        case LIGHT_BOTTOM_LEFT_BOARD:
        case LIGHT_TOP_RIGHT_BOARD:
        case LIGHT_BOTTOM_RIGHT_BOARD:
            sink_board(board, 24);   /* outer boards */
            break;
        case DARK_TOP_LEFT_BOARD:
        case DARK_MIDDLE_BOARD:
        case DARK_BOTTOM_LEFT_BOARD:
        case DARK_TOP_RIGHT_BOARD:
        case DARK_BOTTOM_RIGHT_BOARD:
            sink_board(board, 12);   /* inner boards */
            break;
    }
    board->objAttr->attr0 = ATTR0_8BPP + board->y;
    board->objAttr->attr1 = OBJ_16 + board->x;
    board->objAttr->attr2 = board->startFrame;
}

/* Is player p past the edge of the raft (which shrinks over time)? */
static bool off_the_raft(const Player *p)
{
    return (p->x <= 40 || p->x >= 184) ||
           (timer <= 23 && timer > 11 && (p->x <= 56 || p->x >= 168)) ||
           (timer <= 11 && (p->x <= 72 || p->x >= 152));
}

static void updatePlayers(void)
{
    if (timer > 0) {
        /* Decide once, from the positions at the start of the frame, whether
         * the players touch, so that both are treated the same. */
        bool touching = players[LAPIS].x + 12 >= players[RUBY].x;

        for (unsigned int i = 0; i <= 1; ++i) {
            Player *p = &players[i];
            bool lapis = (p->type == LAPIS);

            if (keyEnable) {
                if (off_the_raft(p)) {
                    if (p->y >= SINK_Y) {
                        /* Sunk: the other player wins if still standing. */
                        if (players[!i].y == RAFT_Y) ++players[lapis ? RUBY : LAPIS].score;
                        level_stop_clock(CLOCK_Y, 64, FONT_WHITE_BLACK);
                        return;
                    }
                    p->startFrame = lapis ? LAPIS_LOSE : RUBY_LOSE;
                    p->cursorFrame = 0;
                    ++p->y;
                } else if (key_hit(lapis ? KEY_L : KEY_R) && p->hitTimer == 0) {
                    /* Step toward the middle. */
                    p->dx = lapis ? 8 : -8;
                    p->x += lapis ? 4 : -4;
                } else if (touching && p->hitTimer == 0) {
                    /* Bumped into the other player: bounce back. */
                    sfx_player(i, -2);
                    p->dx = lapis ? -16 : 16;
                    p->x += lapis ? -8 : 8;
                    p->hitTimer = 30;
                } else if (p->dx != 0 && (frame & 1) == 0) {
                    /* Glide to a stop. */
                    bool dxNeg = p->dx < 0;
                    p->dx = dxNeg ? p->dx + 1 : p->dx - 1;
                    p->x = dxNeg ? p->x - 1 : p->x + 1;
                }
            }
            if (p->y == RAFT_Y) {
                p->startFrame = lapis ? LAPIS_RUN : RUBY_RUN;
                p->cursorFrame = ANIMATE(p->cursorFrame, 3);
            }
            if (p->hitTimer > 0) --p->hitTimer;

            /* Intro: rise up onto the raft. */
            if (!keyEnable && p->y > RAFT_Y && screenX == SCROLL_END) p->y -= 8;
            else keyEnable = true;

            p->objAttr->attr0 = ATTR0_8BPP + p->y;
            p->objAttr->attr1 = (!lapis ? OBJ_16 : OBJ_16_FLIPPED) + p->x;
            p->objAttr->attr2 = p->startFrame + (p->cursorFrame * 8);
        }
    } else if (timer == 0 && !levelEnd) {
        endSequence(4);
    }
}

int level4(void)
{
    level_load(&graphics, fonts, 3);

    initPlayer(&players[LAPIS], &oamBuffer[0], 52, 240, LAPIS);
    initPlayer(&players[RUBY], &oamBuffer[1], 172, 240, RUBY);
    players[RUBY].startFrame = RUBY_IDLE;

    /* The raft: two columns of boards on each side. */
    Board boards[BOARD_COUNT];
    static const struct {
        u8 x, y, tile;
    } layout[BOARD_COUNT] = {
        {52, 104, LIGHT_TOP_LEFT_BOARD}, {52, 120, LIGHT_MIDDLE_BOARD}, {52, 136, LIGHT_BOTTOM_LEFT_BOARD},
        {68, 104, DARK_TOP_LEFT_BOARD}, {68, 120, DARK_MIDDLE_BOARD}, {68, 136, DARK_BOTTOM_LEFT_BOARD},
        {156, 104, DARK_TOP_RIGHT_BOARD}, {156, 120, DARK_MIDDLE_BOARD}, {156, 136, DARK_BOTTOM_RIGHT_BOARD},
        {172, 104, LIGHT_TOP_RIGHT_BOARD}, {172, 120, LIGHT_MIDDLE_BOARD}, {172, 136, LIGHT_BOTTOM_RIGHT_BOARD},
    };
    for (unsigned int i = 0; i < BOARD_COUNT; ++i)
        initBoard(&boards[i], &oamBuffer[BOARD_OBJ + i], layout[i].x, layout[i].y, layout[i].tile);

    /* Clouds drift right one pixel every 4 frames and wrap around. They
     * start just off the left edge until their first move. */
    int cloudsX[CLOUD_COUNT] = {9, 24, 36, 99, 114, 126, 189, 204, 216};
    static const u8 cloudsY[CLOUD_COUNT] = {29, 35, 26, 26, 29, 35, 32, 26, 29};
    for (unsigned int i = 0; i < CLOUD_COUNT; ++i) {
        oamBuffer[CLOUD_OBJ + i].attr0 = ATTR0_8BPP + cloudsY[i];
        oamBuffer[CLOUD_OBJ + i].attr1 = OBJ_16_FLIPPED | OBJ_X(-16);
        oamBuffer[CLOUD_OBJ + i].attr2 = CLOUD;
    }

    level_start(30);
    siprintf(hudStrings[HUD_TIMER], "%02d", 30);

    while (1) {
        VBlankIntrWait();
        if (frame > 20 && level_scrolled_in()) {
            if (keyEnable) key_poll();
            else se_puts(112, CLOCK_Y, hudStrings[HUD_TIMER], FONT_WHITE_BLACK);

            if ((frame & 3) == 0) {
                for (unsigned int i = 0; i < CLOUD_COUNT; ++i) {
                    oamBuffer[CLOUD_OBJ + i].attr1 = OBJ_16_FLIPPED | OBJ_X(cloudsX[i]);
                    if (cloudsX[i] == 240) cloudsX[i] = -29;
                    else ++cloudsX[i];
                }
            }
            /* (The original looped i <= 12 here, one past the end of boards[];
             * on hardware that extra write went to read-only BIOS memory.) */
            for (unsigned int i = 0; i < BOARD_COUNT; ++i) updateBoard(&boards[i]);
            updatePlayers();
            oam_copy(oam_mem, oamBuffer, 128);

            level_tick_clock(CLOCK_Y, 64, FONT_WHITE_BLACK);
            jingleHandler(30, 2);
            if (levelEnd && endJingleTimer == 0) return level_finish(4);
        }
        ++frame;
    }
    return 0;
}
