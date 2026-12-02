/*
 * tome_tosser.c - level 5, TOME TOSSER.
 *
 * Each player has a librarian pacing up and down on a shelf. Hold your
 * button to back away from the middle; release it to throw a book. The
 * farther back you are, the higher the arc. A book that reaches your
 * librarian scores. Most books in 30 seconds wins.
 */

#include <stdio.h>

#include "../../data/gfx.h"
#include "level.h"

#define BOOKS_1 (LEVEL_TILES + 0)
#define BOOKS_2 (LEVEL_TILES + 8)
#define BOOKS_3 (LEVEL_TILES + 16)
#define LIBRARIAN_IDLE (LEVEL_TILES + 24)
#define LIBRARIAN_WIN (LEVEL_TILES + 40)

#define FLOOR_Y 118        /* players' y while playing */
#define LAPIS_HOME_X 74    /* where each player stands to throw */
#define RUBY_HOME_X 150
#define SCORE_Y 136
#define CLOCK_Y 144

typedef struct {
    OBJ_ATTR *objAttr;
    unsigned int startFrame;
    unsigned int cursorFrame;
    unsigned int hitTimer;   /* frames left cheering after a catch */
    int x;
    int y;
    int facing;
    int dy;                  /* pacing direction */
} Librarian;

typedef struct {
    OBJ_ATTR *objAttr;
    unsigned int startFrame;
    unsigned int arc;        /* 0..4: higher the farther the throw started */
    int x;
    int y;
    int d;                   /* step along the arc; 0 = in the player's hands */
} Book;

/*
 * Book flight paths, one row per arc. Each step (every second frame) moves
 * the book by dxTrack (mirrored for Ruby) and dyTrack.
 */
static const int dxTrack[5][29] = {
    {0, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 7, 7, 7, 6, 6, 6, 5, 5, 5, 4, 4, 4, 3, 3, 3, 2, 2, 2},
    {0, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 8, 8, 8, 7, 7, 7, 6, 6, 6, 5, 5, 5, 4, 4, 4, 3, 3, 3},
    {0, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 9, 9, 9, 8, 8, 8, 7, 7, 7, 6, 6, 6, 5, 5, 5, 4, 4, 4},
    {0, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 10, 10, 10, 9, 9, 9, 8, 8, 8, 7, 7, 7, 6, 6, 6, 5, 5, 5},
    {0, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 10, 10, 10, 9, 9, 9, 8, 8, 8, 7, 7, 7, 6, 6, 6, 5, 5, 5},
};
static const int dyTrack[5][29] = {
    {0, -2, -3, -4, -5, -6, -5, -4, -3, -2, -1, -1, -1, 1, 1, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14},
    {0, -3, -4, -5, -6, -7, -6, -5, -4, -3, -2, -1, -1, 1, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15},
    {0, -4, -5, -6, -7, -8, -7, -6, -5, -4, -3, -2, -1, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16},
    {0, -5, -6, -7, -8, -9, -8, -7, -6, -5, -4, -3, -2, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17},
    {0, -6, -7, -8, -9, -10, -9, -8, -7, -6, -5, -4, -3, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18},
};
#define TRACK_STEPS 29

static const LevelGraphics graphics = {
    level5BackgroundTiles, level5BackgroundTilesLen,
    level5BackgroundMap, level5BackgroundMapLen,
    level5BackgroundPal, level5BackgroundPalLen,
    level5SpriteTiles, level5SpriteTilesLen,
    level5SpritePal, level5SpritePalLen,
};

static void initLibrarian(Librarian *librarian, OBJ_ATTR *objAttr, int x, int y, int facing)
{
    librarian->objAttr = objAttr;
    librarian->startFrame = 0;
    librarian->cursorFrame = 0;
    librarian->hitTimer = 0;
    librarian->x = x;
    librarian->y = y;
    librarian->facing = facing;
    librarian->dy = facing;
}

static void initBook(Book *book, OBJ_ATTR *objAttr, int x, int y, int startFrame)
{
    book->objAttr = objAttr;
    book->startFrame = startFrame;
    book->arc = 0;
    book->x = x;
    book->y = y;
    book->d = 0;
}

/* Which arc a throw from x takes: 0 next to home, up to 4 at the far edge. */
static unsigned int arc_for(int x, unsigned int arc)
{
    if ((x <= 74 && x > 59) || (x >= 150 && x < 165)) return 0;
    if ((x <= 59 && x > 44) || (x >= 165 && x < 180)) return 1;
    if ((x <= 44 && x > 29) || (x >= 180 && x < 195)) return 2;
    if ((x <= 29 && x > 14) || (x >= 195 && x < 210)) return 3;
    if (x <= 14 || x >= 210) return 4;
    return arc;
}

static void updateLibrariansAndBooks(Librarian *librarians, Book *books)
{
    if (timer == 0) {
        for (unsigned int i = 0; i <= 1; ++i) {
            books[i].objAttr->attr0 |= ATTR0_HIDE;
            players[i].hitTimer = 0;
            librarians[i].hitTimer = 0;
        }
        return;
    }

    for (unsigned int i = 0; i <= 1; ++i) {
        Librarian *lib = &librarians[i];
        Book *book = &books[i];
        Player *p = &players[i];

        /* Caught: score. */
        if (book->x <= (lib->x + 10) && lib->x <= (book->x + 10) && book->y <= (lib->y + 10) &&
            lib->y <= (book->y + 10)) {
            ++p->score;
            lib->hitTimer = 60;
            hud_set_score(i, SCORE_Y, p->score);
            sfx_player(i, 2);
        }

        if (lib->hitTimer == 0) {
            /* Pace up and down between y=30 and y=72. */
            lib->startFrame = LIBRARIAN_IDLE;
            lib->cursorFrame = ANIMATE(lib->cursorFrame, 31);
            if ((frame & 1) == 0) lib->y += lib->dy;
            if ((lib->dy == -1 && lib->y == 30) || (lib->dy == 1 && lib->y == 72)) lib->dy *= -1;
        } else {
            lib->startFrame = LIBRARIAN_WIN;
            lib->cursorFrame = 0;
            --lib->hitTimer;
        }

        int showHide = ATTR0_8BPP;
        if (p->hitTimer == 59) {
            /* The player just let go: launch. */
            book->arc = arc_for(p->x, book->arc);
            book->d = 1;
        }
        if (book->d >= 1 && book->d < TRACK_STEPS && book->x >= -14 && book->x <= 238 && book->y >= -16 &&
            book->y <= 156) {
            /* In flight. */
            if ((frame & 1) == 0) {
                book->x += !i ? dxTrack[book->arc][book->d] : dxTrack[book->arc][book->d] * -1;
                book->y += dyTrack[book->arc][book->d];
                ++book->d;
            }
            if (lib->hitTimer == 59) book->x = 240;   /* caught: hide it */
        } else {
            /* In the player's hands (bobbing with the idle animation). */
            book->x = p->x;
            if (p->startFrame == (!i ? LAPIS_IDLE : RUBY_IDLE))
                book->y = p->y - (!p->cursorFrame ? 12 : 13);
            else
                book->y = p->y - (!p->cursorFrame ? 15 : 16);
            book->d = 0;
            if (p->dx == (!i ? 2 : -2)) {
                /* Walking back home after a throw: no book until home. The
                 * next book has the next cover. */
                showHide = ATTR0_HIDE;
                if (p->hitTimer == 1) book->startFrame = (book->startFrame == BOOKS_3 ? BOOKS_1 : book->startFrame + 8);
            } else {
                showHide = ATTR0_8BPP;
            }
        }

        lib->objAttr->attr0 = ATTR0_8BPP + lib->y;
        lib->objAttr->attr1 = (lib->facing == FACING_LEFT ? OBJ_16 : OBJ_16_FLIPPED) + lib->x;
        lib->objAttr->attr2 = lib->startFrame + (lib->cursorFrame * 8);
        if (p->y > FLOOR_Y) continue;   /* intro: player not up yet */
        book->objAttr->attr0 = showHide | OBJ_Y(book->y);
        book->objAttr->attr1 = OBJ_16_FLIPPED | OBJ_X(book->x);
        book->objAttr->attr2 = book->startFrame;
    }
}

static void updatePlayers(void)
{
    if (timer > 0) {
        for (unsigned int i = 0; i <= 1; ++i) {
            Player *p = &players[i];
            int key = !i ? KEY_L : KEY_R;
            int home = !i ? LAPIS_HOME_X : RUBY_HOME_X;

            if (keyEnable) {
                if (key_is_down(key) && p->dy == 0) {
                    /* Back away from the middle. */
                    p->dx = !i ? -2 : 2;
                } else if (key_was_down(key) && !key_is_down(key) && p->dy == 0 && p->x != home) {
                    /* Released away from home: throw. */
                    sfx_player(i, -2);
                    p->hitTimer = 60;
                    p->dy = 1;
                } else {
                    /* Walk back home. */
                    p->dx = !i ? 2 : -2;
                    if (p->x == home) p->dy = 0;
                }
            }
            if (p->hitTimer == 0) {
                if (p->y < FLOOR_Y) p->y = FLOOR_Y;
                p->x += p->dx;
                p->x = MAX(!i ? 0 : RUBY_HOME_X, p->x);
                p->x = MIN(!i ? LAPIS_HOME_X : 224, p->x);
                if (p->x == home) p->dx = 0;
                if (p->dx == 0) {
                    p->startFrame = !i ? LAPIS_IDLE : RUBY_IDLE;
                    p->cursorFrame = ANIMATE(p->cursorFrame, 31);
                } else {
                    p->startFrame = !i ? LAPIS_RUN : RUBY_RUN;
                    p->cursorFrame = ANIMATE(p->cursorFrame, 3);
                }
            } else {
                /* Throwing: hop. */
                p->cursorFrame = 0;
                if (p->y > 110) --p->y;
                --p->hitTimer;
            }

            /* Intro: rise up from below the screen. */
            if (!keyEnable && p->y > 120 && screenX == SCROLL_END) p->y -= 8;
            else if (p->y == 120) p->y -= 2;
            else keyEnable = true;

            p->objAttr->attr0 = ATTR0_8BPP + p->y;
            p->objAttr->attr1 = (i ? OBJ_16 : OBJ_16_FLIPPED) + p->x;
            p->objAttr->attr2 = p->startFrame + (p->cursorFrame * 8);
        }
    } else if (timer == 0 && !levelEnd) {
        endSequence(5);
    }
}

int level5(void)
{
    level_load(&graphics, levelFonts, 4);

    initPlayer(&players[LAPIS], &oamBuffer[0], LAPIS_HOME_X, 240, LAPIS);
    initPlayer(&players[RUBY], &oamBuffer[1], RUBY_HOME_X, 240, RUBY);
    Librarian librarians[2];
    initLibrarian(&librarians[0], &oamBuffer[2], 192, 72, FACING_RIGHT);
    initLibrarian(&librarians[1], &oamBuffer[3], 32, 30, FACING_LEFT);
    Book books[2];
    initBook(&books[0], &oamBuffer[4], LAPIS_HOME_X, 105, BOOKS_1);
    initBook(&books[1], &oamBuffer[5], RUBY_HOME_X, 105, BOOKS_2);

    level_start(30);
    siprintf(hudStrings[HUD_TIMER], "%02d", 30);
    siprintf(hudStrings[LAPIS], "L%3d", 0);
    siprintf(hudStrings[RUBY], "R%3d", 0);

    while (1) {
        VBlankIntrWait();
        if (frame > 20 && level_scrolled_in()) {
            if (keyEnable) {
                key_poll();
            } else {
                se_puts(112, CLOCK_Y, hudStrings[HUD_TIMER], FONT_WHITE_BLACK);
                se_puts(48, SCORE_Y, hudStrings[LAPIS], FONT_BLUE_ORANGE);
                se_puts(160, SCORE_Y, hudStrings[RUBY], FONT_RED_GREEN);
            }

            updatePlayers();
            updateLibrariansAndBooks(librarians, books);
            oam_copy(oam_mem, oamBuffer, 128);

            hud_draw_scores(SCORE_Y, librarians[LAPIS].hitTimer > 0, librarians[RUBY].hitTimer > 0);
            level_tick_clock(CLOCK_Y, 40, FONT_WHITE_BLACK);
            jingleHandler(30, 2);
            if (levelEnd && endJingleTimer == 0) return level_finish(5);
        }
        ++frame;
    }
    return 0;
}
