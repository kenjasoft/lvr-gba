/*
 * fruit_falls.c - level 1, FRUIT FALLS.
 *
 * Fruit shakes loose from the trees and falls. Hold your button to run
 * toward the middle, release it to run back to your edge. Catch the most
 * fruit in 30 seconds.
 */

#include <stdio.h>

#include "../../data/gfx.h"
#include "level.h"

#define ORANGE_IDLE (LEVEL_TILES + 0)
#define APPLE_IDLE (LEVEL_TILES + 8)
#define PEAR_IDLE (LEVEL_TILES + 16)

#define FRUIT_COUNT 6
#define GROUND_Y 104       /* players' y while running */
#define CATCH_Y 88         /* fruit at or below this can be caught */
#define FRUIT_LAND_Y 96
#define NOTE_GAP 8         /* frames between two notes, as in the jingles */

typedef struct {
    OBJ_ATTR *objAttr;
    unsigned int startFrame;   /* sprite: orange, apple or pear */
    unsigned int originX;
    unsigned int originY;
    unsigned int x;
    unsigned int y;
    unsigned int speed;        /* fall step mask: 1 = every 2nd frame, 3 = every 4th */
    int timer;                 /* -20..0 hang, 1..20 shake, then fall */
    bool hasLanded;            /* caught or hit the ground */
    bool blinkHidden;          /* on the ground: hidden in this half of the blink */
} Fruit;

static const LevelGraphics graphics = {
    level1BackgroundTiles, level1BackgroundTilesLen,
    level1BackgroundMap, level1BackgroundMapLen,
    level1BackgroundPal, level1BackgroundPalLen,
    level1SpriteTiles, level1SpriteTilesLen,
    level1SpritePal, level1SpritePalLen,
};

/* After a shared catch: frames until Ruby's catch sound plays (0 = none). */
static unsigned int rubySoundDelay;

static void initFruit(Fruit *fruit, OBJ_ATTR *objAttr, unsigned int x, unsigned int y, unsigned int startFrame)
{
    fruit->objAttr = objAttr;
    fruit->x = x;
    fruit->y = y;
    fruit->startFrame = startFrame;
    fruit->originX = x;
    fruit->originY = y;
    fruit->timer = -20;
    fruit->speed = ((getRan(1) & 1) == 0 ? 1 : 3);
    fruit->hasLanded = false;
    fruit->blinkHidden = false;
}

static void updateFruit(Fruit *fruit)
{
    if (timer == 0) {
        fruit->objAttr->attr0 |= ATTR0_HIDE;
        for (unsigned int i = 0; i <= 1; ++i) players[i].hitTimer = 0;
        return;
    }

    if (timer > 0 && timer <= 29) {
        if (fruit->timer > 0) {
            if (fruit->timer <= 20) {
                /* Shake on the branch. */
                if ((frame & 1) == 0) fruit->x = (fruit->x >= fruit->originX ? fruit->originX - 2 : fruit->originX + 2);
            } else if (fruit->y < FRUIT_LAND_Y && !fruit->hasLanded) {
                /* Fall; a player under it catches it. */
                if (fruit->y == fruit->originY) fruit->x = fruit->originX;
                if (fruit->y >= CATCH_Y) {
                    /* Whoever is under it catches it. If both are, the
                     * closer player gets it; at the same distance, both do. */
                    bool under[2];
                    int distance[2];
                    for (unsigned int i = 0; i <= 1; ++i) {
                        under[i] = fruit->x <= (players[i].x + 12) && players[i].x <= (fruit->x + 12);
                        distance[i] = ABS((int)fruit->x - players[i].x);
                    }
                    bool shared = under[LAPIS] && under[RUBY] && distance[LAPIS] == distance[RUBY];
                    for (unsigned int i = 0; i <= 1; ++i) {
                        if (!under[i] || (under[!i] && distance[!i] < distance[i])) continue;
                        ++players[i].score;
                        players[i].hitTimer = 60;
                        hud_set_score(i, 136, players[i].score);
                        fruit->hasLanded = true;
                        fruit->timer = 80;
                        /* Both catch: Lapis's sound now, Ruby's right after. */
                        if (shared && i == RUBY) rubySoundDelay = NOTE_GAP;
                        else sfx_player(i, 2);
                    }
                }
                if (!fruit->hasLanded && (frame & fruit->speed) == 0) ++fruit->y;
            } else if (fruit->y == FRUIT_LAND_Y && !fruit->hasLanded) {
                /* Missed: it hits the ground. */
                fruit->timer = 20;
                fruit->hasLanded = true;
            } else if (fruit->y >= FRUIT_LAND_Y && fruit->y <= 104) {
                if (fruit->y < 104 && (frame & fruit->speed) == 0) ++fruit->y;
                if ((frame & 3) == 0) fruit->blinkHidden = !fruit->blinkHidden;
            }
        }
        ++fruit->timer;
    }

    fruit->objAttr->attr0 = ATTR0_8BPP + fruit->y;
    fruit->objAttr->attr1 = OBJ_16 + fruit->x;
    fruit->objAttr->attr2 = fruit->startFrame;

    if (!fruit->hasLanded) return;
    if (fruit->timer > 20 && fruit->timer < 80) {
        /* On the ground: blink, 4 frames on and 4 frames off. */
        if (fruit->blinkHidden) fruit->objAttr->attr0 |= ATTR0_HIDE;
    } else if (fruit->timer >= 80 && fruit->timer < 110) {
        /* Caught: drop into the player's hands, then vanish. */
        if (fruit->y >= CATCH_Y && fruit->y < 92) ++fruit->y;
        else fruit->objAttr->attr0 |= ATTR0_HIDE;
    } else if (fruit->timer == 110) {
        /* Regrow as the next kind of fruit. */
        fruit->objAttr->attr0 |= ATTR0_HIDE;
        initFruit(fruit, fruit->objAttr, fruit->originX, fruit->originY,
                  (fruit->startFrame == PEAR_IDLE ? ORANGE_IDLE : fruit->startFrame + 8));
    }
}

static void updatePlayers(void)
{
    if (timer > 0) {
        for (unsigned int i = 0; i <= 1; ++i) {
            Player *p = &players[i];
            bool lapis = (p->type == LAPIS);

            if (p->hitTimer <= 30) {
                if (p->y < GROUND_Y) p->y = GROUND_Y;

                /* Holding the button runs toward the middle; releasing runs
                 * back toward the player's own edge. */
                int advance = lapis ? 2 : -2;
                if (keyEnable) {
                    if (key_is_down(lapis ? KEY_L : KEY_R)) {
                        p->dx = advance;
                        p->facing = lapis ? FACING_RIGHT : FACING_LEFT;
                    } else {
                        p->dx = -advance;
                        p->facing = lapis ? FACING_LEFT : FACING_RIGHT;
                    }
                }
                p->x += p->dx;
                p->x = MAX(0, p->x);
                p->x = MIN(224, p->x);
                if (p->x == (lapis ? 0 : 224)) {
                    /* Back home: stand still, facing the middle. */
                    p->dx = 0;
                    p->facing = lapis ? FACING_RIGHT : FACING_LEFT;
                }
                if (p->dx == 0) {
                    p->startFrame = lapis ? LAPIS_IDLE : RUBY_IDLE;
                    p->cursorFrame = ANIMATE(p->cursorFrame, 31);
                } else {
                    p->startFrame = lapis ? LAPIS_RUN : RUBY_RUN;
                    p->cursorFrame = ANIMATE(p->cursorFrame, 3);
                }

                /* Intro: drop in from below the screen. */
                if (p->y > GROUND_Y && screenX == SCROLL_END) p->y -= 8;
                else keyEnable = true;
            } else {
                /* Just caught a fruit: cheer and hop. */
                p->startFrame = lapis ? LAPIS_WIN : RUBY_WIN;
                p->cursorFrame = 0;
                if (p->y > 96) --p->y;
            }
            if (p->hitTimer > 0) --p->hitTimer;

            p->objAttr->attr0 = ATTR0_8BPP + p->y;
            p->objAttr->attr1 = (p->facing == FACING_LEFT ? OBJ_16 : OBJ_16_FLIPPED) + p->x;
            p->objAttr->attr2 = p->startFrame + (p->cursorFrame * 8);
        }
    } else if (timer == 0 && !levelEnd) {
        endSequence(1);
    }
}

int level1(void)
{
    level_load(&graphics, levelFonts, 4);

    initPlayer(&players[LAPIS], &oamBuffer[0], 0, 240, LAPIS);
    initPlayer(&players[RUBY], &oamBuffer[1], 224, 240, RUBY);

    Fruit fruits[FRUIT_COUNT];
    initFruit(&fruits[0], &oamBuffer[2], 21, 4, PEAR_IDLE);
    initFruit(&fruits[1], &oamBuffer[3], 45, 12, ORANGE_IDLE);
    initFruit(&fruits[2], &oamBuffer[4], 107, 12, APPLE_IDLE);
    initFruit(&fruits[3], &oamBuffer[5], 147, 4, PEAR_IDLE);
    initFruit(&fruits[4], &oamBuffer[6], 199, 12, ORANGE_IDLE);
    initFruit(&fruits[5], &oamBuffer[7], 223, 4, APPLE_IDLE);

    level_start(30);
    rubySoundDelay = 0;
    siprintf(hudStrings[HUD_TIMER], "%02d", 30);
    siprintf(hudStrings[LAPIS], "L%3d", 0);
    siprintf(hudStrings[RUBY], "R%3d", 0);

    while (1) {
        VBlankIntrWait();
        if (frame > 20 && level_scrolled_in()) {
            if (keyEnable) {
                key_poll();
            } else {
                se_puts(112, 144, hudStrings[HUD_TIMER], FONT_WHITE_BLACK);
                se_puts(48, 136, hudStrings[LAPIS], FONT_BLUE_ORANGE);
                se_puts(160, 136, hudStrings[RUBY], FONT_RED_GREEN);
            }

            if (rubySoundDelay > 0 && --rubySoundDelay == 0) sfx_player(RUBY, 2);
            for (unsigned int i = 0; i < FRUIT_COUNT; ++i) updateFruit(&fruits[i]);
            updatePlayers();
            oam_copy(oam_mem, oamBuffer, 128);

            hud_draw_scores(136, players[LAPIS].hitTimer > 0, players[RUBY].hitTimer > 0);
            level_tick_clock(144, 64, FONT_BLACK_WHITE);
            jingleHandler(30, 2);
            if (levelEnd && endJingleTimer == 0) return level_finish(1);
        }
        ++frame;
    }
    return 0;
}
