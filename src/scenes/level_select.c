/*
 * level_select.c - pick one level (or go back to the title screen).
 *
 * L moves up the list, R moves down, START plays the shown level. The list
 * is MAIN SCREEN, then levels 1-5. Each entry has a 64x64 icon that slides
 * up from the bottom of the screen when the entry is selected.
 */

#include "../../data/gfx.h"
#include "../audio.h"
#include "../game.h"
#include "../hud.h"

/* 64x64 sprite tiles in levelSelectSpriteTiles. */
#define LEVEL_1_TILE 0
#define UP_ARROW_TILE 128
#define DOWN_ARROW_TILE 256
#define LEVEL_2_TILE 384
#define LEVEL_3_TILE 512
#define LEVEL_4_TILE 640
#define LEVEL_5_TILE 768
#define BACK_TILE 896

/* OAM slots. Entry n's icon is in slot ICON_OBJ + n (n = 0 is MAIN SCREEN). */
#define UP_ARROW_OBJ 0
#define DOWN_ARROW_OBJ 1
#define ICON_OBJ 2

#define ARROW_X 124
#define UP_ARROW_Y 6
#define DOWN_ARROW_Y 90
#define ICON_X 8
#define ICON_START_Y 164   /* below the screen */
#define ICON_Y 56          /* resting position */

static const struct {
    const char *name;
    const char *text;
} entries[LEVEL_COUNT + 1] = {
    {"MAIN SCREEN", "return to the main\nscreen"},
    {"FRUIT FALLS",
     "catch the falling\nfruit\n\nwhoever catches the\nmost fruit wins\n\nhold L/R to advance\nrelease to retreat"},
    {"SLEEP SNEAK",
     "sneak past the\nsleeping bad guy\n\nreach the end of\nthe street to win\n\nmash L/R to tiptoe\ndon't get caught"},
    {"JEWEL JAUNT",
     "invade the vault\nsteal the jewels\n\nwhoever steals the\nmost jewels wins\n\nhold L/R to advance\nrelease to descend"},
    {"RAFT RUMBLE",
     "fight your opponent\nto stay aboard\n\nwhoever gets kicked\noff the raft loses\n\nmash L/R to fight\nstick to the center"},
    {"TOME TOSSER",
     "help the librarians\nput away the books\n\nwhoever passes off\nthe most books wins\n\nhold L/R to back up\nrelease to throw"},
};

static const u16 iconTiles[LEVEL_COUNT + 1] = {
    BACK_TILE, LEVEL_1_TILE, LEVEL_2_TILE, LEVEL_3_TILE, LEVEL_4_TILE, LEVEL_5_TILE,
};

/* Draw the page for an entry; hide the up arrow on the first entry and the
 * down arrow on the last. */
static void draw_entry(unsigned int entry)
{
    se_puts(8, 8, "SELECT\n A\n  LEVEL!", FONT_BLACK);
    se_puts(112, 40, entries[entry].name, FONT_BLACK);
    se_puts(104, 40, "<", FONT_BLUE_BLUE);
    se_puts(200, 40, ">", FONT_RED_RED);
    se_puts(80, 56, entries[entry].text, FONT_BLACK);

    if (entry == 0) oamBuffer[UP_ARROW_OBJ].attr0 |= ATTR0_HIDE;
    else oamBuffer[UP_ARROW_OBJ].attr0 = ATTR0_8BPP + UP_ARROW_Y;
    if (entry == LEVEL_COUNT) oamBuffer[DOWN_ARROW_OBJ].attr0 |= ATTR0_HIDE;
    else oamBuffer[DOWN_ARROW_OBJ].attr0 = ATTR0_8BPP + DOWN_ARROW_Y;
}

/*
 * One step of the slide-in after the selection changed. transitionCount is
 * the icon's y position: it starts at ICON_START_Y and counts down to ICON_Y.
 */
static void displayLevel(unsigned int entry, unsigned int transitionCount)
{
    if (transitionCount == ICON_START_Y) {
        SBB_CLEAR(31);
        se_clrs(104, 40, "<", FONT_BLUE_BLUE);
        se_clrs(200, 40, ">", FONT_RED_RED);
        for (unsigned int i = 0; i < LEVEL_COUNT + 1; ++i) oamBuffer[ICON_OBJ + i].attr0 |= ATTR0_HIDE;
    }
    oamBuffer[ICON_OBJ + entry].attr0 = ATTR0_8BPP + transitionCount;
    if (transitionCount < ICON_Y) return;
    draw_entry(entry);
}

int levelSelect(void)
{
    keys_reset();
    key_poll();
    SBB_CLEAR(31);
    oam_init(oamBuffer, 128);

    VBlankIntrWait();
    memcpy32(pal_obj_mem, levelSelectSpritePal, levelSelectSpritePalLen / 4);
    VBlankIntrWait();
    memcpy32(&tile8_mem[4][0], levelSelectSpriteTiles, levelSelectSpriteTilesLen / 4);

    REG_BG1CNT = BG_CBB(0) | BG_SBB(1) | BG_8BPP | BG_REG_32x32;
    hud_load_fonts(menuFonts, 3);

    unsigned int cursor = SCENE_FRUIT_FALLS;
    unsigned int transitionCount = 0;
    frame = 0;
    bool blink = true;

    OBJ_ATTR *uArrow = &oamBuffer[UP_ARROW_OBJ];
    unsigned int uArrowY = UP_ARROW_Y;
    uArrow->attr0 = (ATTR0_8BPP | ATTR0_HIDE) + uArrowY;
    uArrow->attr1 = OBJ_64 + ARROW_X;
    uArrow->attr2 = UP_ARROW_TILE;

    OBJ_ATTR *dArrow = &oamBuffer[DOWN_ARROW_OBJ];
    unsigned int dArrowY = DOWN_ARROW_Y;
    dArrow->attr0 = (ATTR0_8BPP | ATTR0_HIDE) + dArrowY;
    dArrow->attr1 = OBJ_64 + ARROW_X;
    dArrow->attr2 = DOWN_ARROW_TILE;

    for (unsigned int i = 0; i < LEVEL_COUNT + 1; ++i) {
        OBJ_ATTR *icon = &oamBuffer[ICON_OBJ + i];
        icon->attr0 = ATTR0_8BPP + ICON_START_Y;
        icon->attr1 = OBJ_64 + ICON_X;
        icon->attr2 = iconTiles[i];
    }

    OBJ_ATTR *firstIcon = &oamBuffer[ICON_OBJ + SCENE_FRUIT_FALLS];
    unsigned int firstIconY = ICON_START_Y;

    while (1) {
        VBlankIntrWait();
        if (frame > 20 && frame < 48) {
            /* Opening: slide the Fruit Falls icon up. */
            firstIconY -= 4;
            firstIcon->attr0 = ATTR0_8BPP + firstIconY;
        } else if (frame == 48) {
            draw_entry(SCENE_FRUIT_FALLS);
        } else if (frame > 48) {
            key_poll();
            if (key_hit(KEY_L) && !key_hit(KEY_R) && cursor > 0) {
                --cursor;
                blink = false;
                transitionCount = ICON_START_Y;
                sfx_player(LAPIS, 2);
            } else if (!key_hit(KEY_L) && key_hit(KEY_R) && cursor < LEVEL_COUNT) {
                ++cursor;
                blink = false;
                transitionCount = ICON_START_Y;
                sfx_player(RUBY, 2);
            } else if (key_hit(KEY_START) && transitionCount < ICON_Y) {
                sfx_confirm();
                return cursor == 0 ? SCENE_TITLE : runLevel(cursor);
            }

            if (transitionCount >= ICON_Y) {
                displayLevel(cursor, transitionCount);
                transitionCount -= 4;
                if (transitionCount < ICON_Y) {
                    dArrowY = DOWN_ARROW_Y;
                    uArrowY = UP_ARROW_Y;
                }
            } else {
                /* Idle: blink the "< >" around the name, bob the arrows. */
                if ((frame & 7) == 0) {
                    if (blink) {
                        se_clrs(104, 40, "<", FONT_BLUE_BLUE);
                        se_clrs(200, 40, ">", FONT_RED_RED);
                    } else {
                        se_puts(104, 40, "<", FONT_BLUE_BLUE);
                        se_puts(200, 40, ">", FONT_RED_RED);
                    }
                    blink = !blink;
                }
                if ((frame & 15) == 0) {
                    if (cursor < LEVEL_COUNT) {
                        dArrowY = (dArrowY == DOWN_ARROW_Y ? DOWN_ARROW_Y + 4 : DOWN_ARROW_Y);
                        dArrow->attr0 = ATTR0_8BPP + dArrowY;
                    }
                    if (cursor > 0) {
                        uArrowY = (uArrowY == UP_ARROW_Y ? UP_ARROW_Y - 4 : UP_ARROW_Y);
                        uArrow->attr0 = ATTR0_8BPP + uArrowY;
                    }
                }
            }
        }
        ++frame;
        oam_copy(oam_mem, oamBuffer, 128);
    }
    return 0;
}
