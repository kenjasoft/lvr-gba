/*
 * level.h - the parts every minigame shares.
 *
 * A level runs like this:
 *   1. level_load(): clear the screen, copy the level's graphics, set fonts.
 *   2. The level places its sprites, then level_start() resets the clock.
 *   3. Each frame: after a 20-frame pause, level_scrolled_in() scrolls the
 *      background in from the right (8 px per frame). Then the level runs:
 *      the start jingle plays, the clock counts down, and when time is up
 *      endSequence() walks both players to the podium and shows the winner.
 *   4. When the end jingle is done, level_finish() goes on to the
 *      tournament screen or to "TRY AGAIN?".
 */

#ifndef LVR_LEVEL_H
#define LVR_LEVEL_H

#include "../audio.h"
#include "../game.h"
#include "../hud.h"

/* Sprite tiles that are the same in every level's sprite sheet. */
#define LAPIS_IDLE 0
#define LAPIS_RUN 16
#define LAPIS_LOSE 32
#define RUBY_IDLE 40
#define RUBY_RUN 56
#define RUBY_LOSE 72
#define LAPIS_WIN 80
#define RUBY_WIN 88
#define LEVEL_TILES 96   /* first level-specific sprite tile */

#define SCROLL_END 256   /* screenX when the background has scrolled in */

typedef struct {
    const unsigned int *bgTiles;
    unsigned int bgTilesLen;
    const unsigned int *bgMap;
    unsigned int bgMapLen;
    const unsigned int *bgPal;
    unsigned int bgPalLen;
    const unsigned int *objTiles;
    unsigned int objTilesLen;
    const unsigned int *objPal;
    unsigned int objPalLen;
} LevelGraphics;

/* Clear the screen and load graphics and fonts. Takes two frames. */
void level_load(const LevelGraphics *gfx, const FontSetup *fonts, int fontCount);

/* Reset the per-level state. `seconds` is the clock start value. */
void level_start(unsigned int seconds);

/* Scroll the background in. Returns true once it is fully in. */
bool level_scrolled_in(void);

/* Count the clock down once every 64 frames and redraw it at row clockY.
 * "START!" shows at (96, startY) for one second, from the first tick. */
void level_tick_clock(int clockY, int startY, u16 startFont);

/* End the round early: set the clock to 0, draw "00" at row clockY and
 * erase "START!" at (96, startY). */
void level_stop_clock(int clockY, int startY, u16 startFont);

/* Walk both players to the podium and show "L WINS!!", "R WINS!!" or
 * "TIE!". Sets levelEnd and starts the end jingle when they arrive. */
void endSequence(unsigned int level);

/* After the level: the tournament screen, or "TRY AGAIN?". */
int level_finish(int level);

/* The five levels. */
int level1(void);
int level2(void);
int level3(void);
int level4(void);
int level5(void);

#endif
