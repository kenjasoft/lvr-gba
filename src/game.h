/*
 * LvR, a little two-player minigame compilation for the Game Boy Advance.
 *
 * Created by kenjasoft on 8/1/17.
 *
 * game.h - state and types shared by every scene.
 */

#ifndef LVR_GAME_H
#define LVR_GAME_H

#include <tonc.h>   /* also defines bool/true/false (do not mix with stdbool.h) */

/* ---- Scenes -----------------------------------------------------------------
 * Every scene function returns the id of the scene that main() runs next.
 * Some scenes start the next scene directly instead (for example the title
 * screen calls level_select()); that skips main()'s extra VBlank wait, and the
 * game's timing depends on it, so keep those calls where they are.
 */
enum {
    SCENE_TITLE = 0,
    SCENE_FRUIT_FALLS = 1,   /* level 1 */
    SCENE_SLEEP_SNEAK = 2,   /* level 2 */
    SCENE_JEWEL_JAUNT = 3,   /* level 3 */
    SCENE_RAFT_RUMBLE = 4,   /* level 4 */
    SCENE_TOME_TOSSER = 5,   /* level 5 */
};
#define LEVEL_COUNT 5

/* ---- Players ---------------------------------------------------------------- */

#define LAPIS 0   /* player 1: left side, L button, blue */
#define RUBY 1    /* player 2: right side, R button, red */

/* Sprites are drawn facing left; FACING_RIGHT sprites are flipped. */
#define FACING_RIGHT -1
#define FACING_LEFT 1

typedef struct {
    OBJ_ATTR *objAttr;
    unsigned int type;          /* LAPIS or RUBY */
    unsigned int startFrame;    /* first tile of the current animation */
    unsigned int cursorFrame;   /* animation frame (0 or 1) */
    unsigned int score;
    unsigned int hitTimer;      /* frames left in a hit/score reaction */
    int x;
    int y;
    int facing;
    int dx;
    int dy;
} Player;

void initPlayer(Player *player, OBJ_ATTR *objAttr, int x, int y, unsigned int type);

/* Advance a two-frame animation every (mask + 1) frames. */
#define ANIMATE(cursor, mask) ((((frame & (mask)) == 0) ? (cursor) + 1 : (cursor)) & 1)

/* ---- OBJ attributes ------------------------------------------------------------
 * All game sprites are 8bpp. OBJ_16 is a 16x16 sprite; OBJ_16_FLIPPED is the
 * same sprite mirrored horizontally. (The original code wrote the flipped form
 * as ATTR1_AFF_ID(40), which is the same value, 0x5000.)
 *
 * Most code adds the position to these flags (flags + x). That is only safe
 * for 0 <= x < 512: a negative x would borrow from the flag bits and clear
 * ATTR1_HFLIP. Where a sprite can move off the left or top edge, use
 * flags | OBJ_X(x) and flags | OBJ_Y(y), which keep the position in its bits.
 */
#define OBJ_16 ATTR1_SIZE_16
#define OBJ_16_FLIPPED (ATTR1_SIZE_16 | ATTR1_HFLIP)
#define OBJ_64 ATTR1_SIZE_64
#define OBJ_X(x) ((x) & ATTR1_X_MASK)
#define OBJ_Y(y) ((y) & ATTR0_Y_MASK)

/* ---- Shared state ---------------------------------------------------------------- */

extern OBJ_ATTR oamBuffer[128];   /* copied to OAM with oam_copy() each frame */
extern Player players[2];

/* HUD text, indexed by LAPIS, RUBY or HUD_TIMER. */
#define HUD_TIMER 2
extern char hudStrings[3][8];

extern unsigned long frame;       /* frames since the current scene started */
extern unsigned int timer;        /* level countdown, in units of 64 frames */
extern unsigned int screenX;      /* level scroll-in position, 0..256 */
extern unsigned int seed;
extern unsigned int startJingleTimer;
extern unsigned int endJingleTimer;
extern bool keyEnable;            /* players may move */
extern bool levelEnd;             /* the end-of-level sequence has finished */

/* Tournament progress. tournamentRound is 0 outside a tournament. */
extern const unsigned int *tournamentOrder;
extern unsigned int tournamentRound;
extern unsigned int lapisTournamentScore;
extern unsigned int rubyTournamentScore;

/* Reseeds tonc's qran() from seed and frame, then returns qran(). */
int getRan(int factor);

/* Forget all key state, so that keys held during a scene change do not count. */
static inline void keys_reset(void)
{
    __key_curr = 0;
    __key_prev = 0;
}

/* ---- Scene entry points (src/scenes and src/levels) ----------------------------- */

int introTitleScreen(void);
int titleScreen(void);
int levelSelect(void);
int tournament(void);
int playAgain(int level);
int runLevel(int level);

#endif
