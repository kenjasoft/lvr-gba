/*
 * jewel_jaunt.c - level 3, JEWEL JAUNT.
 *
 * Both players hang on ropes at the top of a vault. Hold your button to
 * move toward the middle along the ceiling; release it to drop down on the
 * rope. Touch a blinking jewel on the way down to grab it, then climb back
 * up and return to your corner. Most jewels in 30 seconds wins.
 */

#include <stdio.h>

#include "../../data/gfx.h"
#include "level.h"

#define PURPLE_GEM (LEVEL_TILES + 0)
#define ORANGE_GEM (LEVEL_TILES + 8)
#define BLUE_GEM (LEVEL_TILES + 16)
#define LAPIS_ROPE_IDLE (LEVEL_TILES + 24)
#define LAPIS_ROPE_LOSE (LEVEL_TILES + 40)
#define LAPIS_ROPE_WIN (LEVEL_TILES + 48)
#define ROPE (LEVEL_TILES + 56)
#define RUBY_ROPE_IDLE (LEVEL_TILES + 64)
#define RUBY_ROPE_LOSE (LEVEL_TILES + 80)
#define RUBY_ROPE_WIN (LEVEL_TILES + 88)
#define LAPIS_ROPE_FALL (LEVEL_TILES + 96)
#define RUBY_ROPE_FALL (LEVEL_TILES + 104)

#define TOP_Y 16       /* players' y at the ceiling */
#define BOTTOM_Y 144   /* players' y at the bottom of a drop */
#define SCORE_Y 16
#define CLOCK_Y 8

/*
 * OAM layout: 0-1 players, 2-4 gems, 5-22 rope segments. Slot 5 (Lapis) and
 * 6 (Ruby) are the rope anchors at y=0. While a player drops, a segment is
 * shown every 16 pixels: Lapis uses slot y/16 + 7, Ruby slot y/16 + 14.
 */
#define GEM_OBJ 2
#define ROPE_ANCHOR_OBJ 5
#define ROPE_FIRST_OBJ 5
#define ROPE_LAST_OBJ 22
#define LAPIS_ROPE_BASE 7
#define RUBY_ROPE_BASE 14

typedef struct {
    OBJ_ATTR *objAttr;
    unsigned int startFrame;
    unsigned int originsX[3];   /* the three spots this gem cycles through */
    unsigned int originsY[3];
    unsigned int cursorOrigin;
    unsigned int timer;         /* frames hidden after being grabbed */
    bool blink;
} Gem;

static const LevelGraphics graphics = {
    level3BackgroundTiles, level3BackgroundTilesLen,
    level3BackgroundMap, level3BackgroundMapLen,
    level3BackgroundPal, level3BackgroundPalLen,
    level3SpriteTiles, level3SpriteTilesLen,
    level3SpritePal, level3SpritePalLen,
};

static void initGem(Gem *gem, OBJ_ATTR *objAttr, unsigned int startFrame)
{
    static const unsigned int spots[3][2][3] = {
        /* x0, x1, x2 / y0, y1, y2 */
        {{144, 88, 68}, {133, 141, 117}},    /* purple */
        {{36, 160, 104}, {137, 129, 129}},   /* orange */
        {{188, 52, 128}, {141, 133, 133}},   /* blue */
    };
    unsigned int kind = (startFrame - PURPLE_GEM) / 8;

    gem->objAttr = objAttr;
    gem->objAttr->attr1 = OBJ_16_FLIPPED + 240;
    gem->startFrame = startFrame;
    for (unsigned int i = 0; i < 3; ++i) {
        gem->originsX[i] = spots[kind][0][i];
        gem->originsY[i] = spots[kind][1][i];
    }
    gem->cursorOrigin = 0;
    gem->timer = 0;
    gem->blink = false;
}

static void updateGem(Gem *gem)
{
    if (gem->timer > 0) {
        --gem->timer;
        return;
    }
    unsigned int gx = gem->originsX[gem->cursorOrigin];
    unsigned int gy = gem->originsY[gem->cursorOrigin];

    /* Blink by switching between the normal and the mirrored sprite. */
    gem->objAttr->attr0 = ATTR0_8BPP + gy;
    if ((frame & 1) == 0) {
        gem->objAttr->attr1 = (gem->blink ? OBJ_16 : OBJ_16_FLIPPED) + gx;
        gem->blink = !gem->blink;
    }
    gem->objAttr->attr2 = gem->startFrame;

    for (unsigned int i = 0; i <= 1; ++i) {
        Player *p = &players[i];
        /* Only a player who is dropping, near the bottom, can grab it. */
        if (p->dy == -1 || p->y + 16 < 122 || p->y + 16 > 146) continue;
        if (p->y + 16 == gem->originsY[gem->cursorOrigin] + 5 &&
            gem->originsX[gem->cursorOrigin] <= (p->x + 10) && p->x <= (gem->originsX[gem->cursorOrigin] + 10)) {
            sfx_player(i, 2);
            p->hitTimer = 1;
            ++p->score;
            hud_set_score(i, SCORE_Y, p->score);
            /* Hide it and move it to its next spot. */
            gem->objAttr->attr1 = OBJ_16_FLIPPED + 240;
            gem->cursorOrigin = (gem->cursorOrigin == 2 ? 0 : gem->cursorOrigin + 1);
            gem->timer = 40;
        }
    }
}

static void updatePlayers(void)
{
    if (timer > 0) {
        for (unsigned int i = 0; i <= 1; ++i) {
            Player *p = &players[i];
            bool lapis = (p->type == LAPIS);
            unsigned int key = lapis ? KEY_L : KEY_R;

            /* dy: 0 = on the ceiling, 1 = dropping, -1 = climbing back. */
            if (p->dy == 0) {
                if (key_is_down(key)) {
                    p->x += (lapis ? 2 : -2);
                } else if (key_was_down(key)) {
                    /* Released: start the drop. */
                    p->dy = 1;
                    unsigned int b = lapis ? 7 : 8;
                    oamBuffer[b].attr0 = ATTR0_8BPP + p->y;
                    oamBuffer[b].attr1 = (lapis ? OBJ_16 : OBJ_16_FLIPPED) + p->x;
                }
            }
            if (p->dy == 1) {
                p->y += 2;
            } else if (p->dy == -1) {
                if (p->y == TOP_Y && p->x == (lapis ? 0 : 224)) {
                    /* Back in the corner. */
                    p->dy = 0;
                    p->hitTimer = 0;
                } else if (p->y == TOP_Y) {
                    oamBuffer[lapis ? 7 : 8].attr0 |= ATTR0_HIDE;
                    p->x += (lapis ? -2 : 2);
                } else {
                    p->y -= 2;
                }
            }
            p->x = MAX(0, p->x);
            p->x = MIN(224, p->x);
            p->y = MAX(TOP_Y, p->y);
            p->y = MIN(BOTTOM_Y, p->y);

            /* Show or hide the rope segment at each 16-pixel step. */
            if ((p->y & 15) == 0) {
                unsigned int b = (p->y / 16) + (lapis ? LAPIS_ROPE_BASE : RUBY_ROPE_BASE);
                if (p->dy == 1 && p->y < BOTTOM_Y) {
                    oamBuffer[b].attr0 = ATTR0_8BPP + p->y;
                    oamBuffer[b].attr1 = (lapis ? OBJ_16 : OBJ_16_FLIPPED) + p->x;
                } else if (p->dy == -1 && p->y > TOP_Y) {
                    oamBuffer[b].attr0 |= ATTR0_HIDE;
                }
            }
            /* The anchor follows the player along the ceiling. */
            if (p->dy == 0 || (p->dy == -1 && p->y == TOP_Y)) {
                if (lapis) oamBuffer[ROPE_ANCHOR_OBJ].attr1 = OBJ_16 + p->x;
                else oamBuffer[ROPE_ANCHOR_OBJ + 1].attr1 = OBJ_16_FLIPPED + p->x;
            }

            if (p->dy == 0) {
                p->startFrame = lapis ? LAPIS_ROPE_IDLE : RUBY_ROPE_IDLE;
                p->cursorFrame = ANIMATE(p->cursorFrame, 31);
            } else if (p->dy == 1) {
                p->startFrame = lapis ? LAPIS_ROPE_FALL : RUBY_ROPE_FALL;
                p->cursorFrame = 0;
                if (p->y == BOTTOM_Y) p->dy = -1;
            }
            if (p->dy == -1) {
                /* Climbing: happy with a jewel, sad without. */
                if (p->hitTimer > 0) p->startFrame = lapis ? LAPIS_ROPE_WIN : RUBY_ROPE_WIN;
                else p->startFrame = lapis ? LAPIS_ROPE_LOSE : RUBY_ROPE_LOSE;
                p->cursorFrame = 0;
            }

            p->objAttr->attr0 = ATTR0_8BPP + p->y;
            p->objAttr->attr1 = OBJ_16 + p->x;
            p->objAttr->attr2 = p->startFrame + (p->cursorFrame * 8);
        }
    } else if (timer == 0 && !levelEnd) {
        for (unsigned int i = ROPE_FIRST_OBJ; i <= ROPE_LAST_OBJ; ++i) oamBuffer[i].attr0 |= ATTR0_HIDE;
        for (unsigned int i = 0; i <= 1; ++i) players[i].hitTimer = 0;
        endSequence(3);
    }
}

int level3(void)
{
    level_load(&graphics, levelFonts, 4);

    initPlayer(&players[LAPIS], &oamBuffer[0], 104, 64, LAPIS);
    initPlayer(&players[RUBY], &oamBuffer[1], 120, 64, RUBY);
    for (unsigned int i = 0; i <= 1; ++i) players[i].dy = -1;   /* start by climbing up */

    Gem gems[3];
    initGem(&gems[0], &oamBuffer[GEM_OBJ + 0], PURPLE_GEM);
    initGem(&gems[1], &oamBuffer[GEM_OBJ + 1], ORANGE_GEM);
    initGem(&gems[2], &oamBuffer[GEM_OBJ + 2], BLUE_GEM);

    /* The ropes the players start on (they hang at y=64). */
    static const struct {
        u8 obj, y, x;
        u16 flags;
    } startRope[8] = {
        {5, 0, 104, OBJ_16}, {6, 0, 120, OBJ_16_FLIPPED},
        {7, 16, 104, OBJ_16}, {8, 16, 120, OBJ_16_FLIPPED},
        {9, 32, 104, OBJ_16}, {10, 48, 104, OBJ_16},
        {16, 32, 120, OBJ_16_FLIPPED}, {17, 48, 120, OBJ_16_FLIPPED},
    };
    for (unsigned int i = 0; i < 8; ++i) {
        oamBuffer[startRope[i].obj].attr0 = ATTR0_8BPP + startRope[i].y;
        oamBuffer[startRope[i].obj].attr1 = startRope[i].flags + startRope[i].x;
    }
    for (unsigned int i = ROPE_FIRST_OBJ; i <= ROPE_LAST_OBJ; ++i) oamBuffer[i].attr2 = ROPE;

    /* The clock starts at 31 so that "30" shows when the level begins. */
    level_start(31);
    bool clockShown = false;

    siprintf(hudStrings[HUD_TIMER], "%02d", 30);
    siprintf(hudStrings[LAPIS], "L%3d", 0);
    siprintf(hudStrings[RUBY], "R%3d", 0);

    while (1) {
        VBlankIntrWait();
        if (frame > 20 && level_scrolled_in()) {
            key_poll();

            for (unsigned int i = 0; i <= 2; ++i) updateGem(&gems[i]);
            updatePlayers();
            oam_copy(oam_mem, oamBuffer, 128);

            hud_draw_scores(SCORE_Y, players[LAPIS].hitTimer > 0, players[RUBY].hitTimer > 0);
            if (!clockShown) {
                se_puts(112, CLOCK_Y, hudStrings[HUD_TIMER], FONT_WHITE_BLACK);
                clockShown = true;
            }

            level_tick_clock(CLOCK_Y, 64, FONT_WHITE_BLACK);
            jingleHandler(30, -2);
            if (levelEnd && endJingleTimer == 0) return level_finish(3);
        }
        ++frame;
    }
    return 0;
}
