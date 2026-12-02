/*
 * sleep_sneak.c - level 2, SLEEP SNEAK.
 *
 * Tap your button to tiptoe down the street past a sleeping bad guy. When
 * he wakes up ("zzz" disappears and he shakes), anyone who moves gets a
 * "Shhhhh!" thrown at them and is pushed back. First to the end wins; the
 * score is the distance walked, in percent.
 */

#include <stdio.h>

#include "../../data/gfx.h"
#include "level.h"

#define SLEEPY_IDLE (LEVEL_TILES + 0)
#define SLEEPY_AWAKE (LEVEL_TILES + 16)
#define SLEEPY_STAND (LEVEL_TILES + 24)

#define GOAL_X 224           /* a player's x when they reach the end */
#define LAPIS_WALK_Y 112
#define RUBY_WALK_Y 128
#define SCORE_Y 144
#define SHHH_LAPIS_Y 120
#define SHHH_RUBY_Y 136
#define ZZZ_X 152
#define ZZZ_Y 80

typedef struct {
    OBJ_ATTR *objAttr;
    unsigned int startFrame;
    unsigned int cursorFrame;
    unsigned int originX;
    unsigned int originY;
    unsigned int x;
    unsigned int y;
    unsigned int sleepLimit;   /* frames asleep before waking up */
    unsigned int lapisTextX;   /* x of the "Shhhhh!" flying at Lapis */
    unsigned int rubyTextX;
    int timer;                 /* <0 awake; 0..240 asleep ("z", "zz", "zzz") */
    int timer2;                /* frames asleep so far */
    int timer3;                /* <0 while scolding someone who moved */
    bool lapisMoved;
    bool rubyMoved;
    bool lapisCollided;
    bool rubyCollided;
} Sleepy;

static const LevelGraphics graphics = {
    level2BackgroundTiles, level2BackgroundTilesLen,
    level2BackgroundMap, level2BackgroundMapLen,
    level2BackgroundPal, level2BackgroundPalLen,
    level2SpriteTiles, level2SpriteTilesLen,
    level2SpritePal, level2SpritePalLen,
};

static const FontSetup fonts[5] = {
    FONT_SETUP(FONT_BLUE_ORANGE, COLOR_BLUE, COLOR_ORANGE, FONT_SHADOW),
    FONT_SETUP(FONT_RED_GREEN, COLOR_RED, COLOR_GREEN, FONT_SHADOW),
    FONT_SETUP(FONT_WHITE_BLACK, COLOR_WHITE, COLOR_BLACK, FONT_SHADOW),
    FONT_SETUP(FONT_BLACK_WHITE, COLOR_BLACK, COLOR_WHITE, FONT_SHADOW),
    FONT_SETUP(FONT_PURPLE_HAZEL, COLOR_PURPLE, COLOR_HAZEL, FONT_SHADOW),
};

/* How long the next nap lasts: 200 (1 in 4), else 600 or 400 frames. */
static unsigned int random_sleep_limit(void)
{
    return ((getRan(1) & 3) == 0 ? 200 : ((getRan(1) & 1) == 0 ? 600 : 400));
}

/* Throw "Shhhhh!" at a player who moved. Returns true when it hits them. */
static bool throw_shush(unsigned int *textX, int textY, const Player *target)
{
    text_clrs_clipped(*textX, textY, "Shhhhh!", FONT_PURPLE_HAZEL);
    if (*textX - 4 > target->x + 12) {
        *textX -= 4;
        text_puts_clipped(*textX, textY, "Shhhhh!", FONT_PURPLE_HAZEL);
        return false;
    }
    return true;
}

static bool game_over(void)
{
    return players[LAPIS].score >= GOAL_X || players[RUBY].score >= GOAL_X;
}

/* Will updateSleepy() take its "awake and watching" branch this frame? */
static bool guard_awake(const Sleepy *s)
{
    if (s->y > 90 || game_over()) return false;
    return s->timer2 == s->sleepLimit || (s->timer < 0 && s->timer2 >= 0);
}

static void updateSleepy(Sleepy *s)
{
    bool gameOver = game_over();

    if (s->y > 90) {
        /* Intro: rise into place. */
        s->y -= 8;
    } else {
        if (s->timer2 == s->sleepLimit && !gameOver) {
            /* Wake up. */
            s->timer = -60;
            s->sleepLimit = random_sleep_limit();
        }

        if (s->timer < 0 && s->timer2 >= 0 && !gameOver) {
            /* Awake and shaking: watch for anyone pressing their button. */
            if ((frame & 3) == 0) s->x = (s->x >= s->originX ? s->originX - 2 : s->originX + 2);
            s->startFrame = SLEEPY_AWAKE;
            s->cursorFrame = 0;
            s->timer2 = 0;
            se_clrs(ZZZ_X, ZZZ_Y, "zzz", FONT_PURPLE_HAZEL);
            if (key_hit(KEY_L) || key_hit(KEY_R)) {
                if (key_hit(KEY_L)) s->lapisMoved = true;
                if (key_hit(KEY_R)) s->rubyMoved = true;
                s->timer3 = -110;
            }
        } else if ((s->lapisMoved || s->rubyMoved) && s->timer3 < 0 && !gameOver) {
            /* Caught someone: stand up, stomp, and shush them. */
            keyEnable = false;
            s->startFrame = SLEEPY_STAND;
            s->cursorFrame = 0;
            if (s->timer3 >= -70 && s->timer3 < -66) s->y -= 2;
            else if (s->timer3 >= -66 && s->timer3 < -62) s->y += 2;
            else if (s->timer3 >= -48 && s->timer3 < -44) s->y -= 2;
            else if (s->timer3 >= -44 && s->timer3 < -40) s->y += 2;
            if (s->lapisMoved && s->timer3 >= -70 && !s->lapisCollided) {
                if (throw_shush(&s->lapisTextX, SHHH_LAPIS_Y, &players[LAPIS])) {
                    s->lapisCollided = true;
                    players[LAPIS].hitTimer = 60;
                }
            }
            if (s->rubyMoved && s->timer3 >= -70 && !s->rubyCollided) {
                if (throw_shush(&s->rubyTextX, SHHH_RUBY_Y, &players[RUBY])) {
                    s->rubyCollided = true;
                    players[RUBY].hitTimer = 60;
                }
            }
            ++s->timer3;
            if (s->timer3 == 0) s->timer = 0;
        } else {
            /* Asleep: players may move, "z", "zz", "zzz" builds up. */
            keyEnable = true;
            s->lapisMoved = false;
            s->rubyMoved = false;
            s->lapisCollided = false;
            s->rubyCollided = false;
            s->lapisTextX = 240;
            s->rubyTextX = 240;
            s->x = s->originX;
            s->startFrame = SLEEPY_IDLE;
            s->cursorFrame = ANIMATE(s->cursorFrame, 63);
            if (s->timer >= 60 && s->timer < 120) se_puts(ZZZ_X, ZZZ_Y, "z", FONT_PURPLE_HAZEL);
            else if (s->timer >= 120 && s->timer < 180) se_puts(ZZZ_X, ZZZ_Y, "zz", FONT_PURPLE_HAZEL);
            else if (s->timer >= 180 && s->timer < 240) se_puts(ZZZ_X, ZZZ_Y, "zzz", FONT_PURPLE_HAZEL);
            else if (s->timer >= 240) {
                se_clrs(ZZZ_X, ZZZ_Y, "zzz", FONT_PURPLE_HAZEL);
                s->timer = -1;
            }
            ++s->timer2;
        }
        ++s->timer;
    }
    s->objAttr->attr0 = ATTR0_8BPP + s->y;
    s->objAttr->attr1 = OBJ_16 + s->x;
    s->objAttr->attr2 = s->startFrame + (s->cursorFrame * 8);
}

/* Score shown as percent of the street walked. */
static int progress_percent(const Player *p)
{
    return ((p->x * 200) + 224) / 448;
}

/* guardAwake: a press now gets the player caught and does not move them. */
static void updatePlayers(bool guardAwake)
{
    if (players[LAPIS].score < GOAL_X && players[RUBY].score < GOAL_X) {
        for (unsigned int i = 0; i <= 1; ++i) {
            Player *p = &players[i];
            bool lapis = (p->type == LAPIS);

            if (p->hitTimer == 0) {
                /* Each press is one step. */
                if (keyEnable && key_hit(lapis ? KEY_L : KEY_R)) {
                    p->dx = guardAwake ? 0 : 2;
                    sfx_player(i, -2);
                } else {
                    p->dx = 0;
                }
                p->x += p->dx;
                p->x = MAX(0, p->x);
                p->x = MIN(GOAL_X, p->x);
                p->startFrame = lapis ? LAPIS_IDLE : RUBY_IDLE;
                p->cursorFrame = ANIMATE(p->cursorFrame, 31);
                if (p->dx > 0) hud_set_score(i, SCORE_Y, progress_percent(p));

                /* Intro: walk up from below the screen. This runs once per
                 * player, so both players rise 8 pixels per frame, the same
                 * speed as the other levels' intros. */
                if ((players[LAPIS].y > LAPIS_WALK_Y || players[RUBY].y > RUBY_WALK_Y) && screenX == SCROLL_END) {
                    if (players[LAPIS].y > LAPIS_WALK_Y) players[LAPIS].y -= 4;
                    if (players[RUBY].y > RUBY_WALK_Y) players[RUBY].y -= 4;
                }
            } else {
                /* Shushed: pushed back for 10 frames. */
                p->startFrame = lapis ? LAPIS_LOSE : RUBY_LOSE;
                p->cursorFrame = 0;
                if (p->hitTimer > 50 && p->x >= 4) p->x -= 4;
                hud_set_score(i, SCORE_Y, progress_percent(p));
            }
            if (p->hitTimer > 0) --p->hitTimer;
            p->score = p->x;

            p->objAttr->attr0 = ATTR0_8BPP + p->y;
            p->objAttr->attr1 = OBJ_16_FLIPPED + p->x;
            p->objAttr->attr2 = p->startFrame + (p->cursorFrame * 8);
        }
    } else if (!levelEnd) {
        endSequence(2);
    }
}

int level2(void)
{
    level_load(&graphics, fonts, 5);

    initPlayer(&players[LAPIS], &oamBuffer[0], 0, 224, LAPIS);
    initPlayer(&players[RUBY], &oamBuffer[1], 0, 240, RUBY);
    for (unsigned int i = 0; i <= 1; ++i) players[i].facing = FACING_RIGHT;

    Sleepy s = {
        .objAttr = &oamBuffer[2],
        .startFrame = SLEEPY_IDLE,
        .cursorFrame = 0,
        .originX = 144,
        .originY = 90,
        .x = 144,
        .y = 240,
        .sleepLimit = random_sleep_limit(),
        .lapisTextX = 240,
        .rubyTextX = 240,
        .timer = -60,
        .timer2 = 0,
        .timer3 = 0,
        .lapisMoved = false,
        .rubyMoved = false,
        .lapisCollided = false,
        .rubyCollided = false,
    };

    /* No clock here: timer only times the "START!" message. */
    level_start(3);
    siprintf(hudStrings[LAPIS], "L%3d", 0);
    siprintf(hudStrings[RUBY], "R%3d", 0);

    while (1) {
        VBlankIntrWait();
        if (frame > 20 && level_scrolled_in()) {
            if (keyEnable) key_poll();

            updatePlayers(guard_awake(&s));
            updateSleepy(&s);
            oam_copy(oam_mem, oamBuffer, 128);

            hud_draw_scores(SCORE_Y, players[LAPIS].hitTimer > 0, players[RUBY].hitTimer > 0);

            if (timer > 0 && (frame & 63) == 0) {
                --timer;
                if (timer > 1) {
                    se_puts(96, 48, "START!", FONT_WHITE_BLACK);
                } else {
                    se_clrs(96, 48, "START!", FONT_WHITE_BLACK);
                    timer = 0;
                }
            }
            jingleHandler(3, -2);
            if (levelEnd && endJingleTimer == 0) return level_finish(2);
        }
        ++frame;
    }
    return 0;
}
