/*
 * play_again.c - "TRY AGAIN?" after a level played from level select.
 */

#include "../../data/gfx.h"
#include "../hud.h"
#include "menu.h"

/* YES (option 0) and NO (option 1). */
static const MenuLayout playAgainLayout = {
    .leftX = {96, 104},
    .rightX = {136, 128},
    .y = {80, 88},
};

/* Returns `level` to play it again, or SCENE_TITLE. */
int playAgain(int level)
{
    Menu menu;

    keys_reset();
    key_poll();

    /* Let the result sink in first. */
    for (unsigned int i = 0; i < 150; ++i) VBlankIntrWait();

    SBB_CLEAR(31);
    oam_init(oamBuffer, 128);
    memcpy32(pal_bg_mem, titleScreenBackgroundPal, titleScreenBackgroundPalLen / 4);
    REG_BG1CNT = BG_CBB(0) | BG_SBB(1) | BG_8BPP | BG_REG_32x32;
    hud_load_fonts(menuFonts, 3);

    menu_init(&menu, &playAgainLayout);
    frame = 0;

    se_puts(80, 64, "TRY AGAIN?", FONT_BLACK);
    se_puts(104, 80, "YES!", FONT_BLACK);
    se_puts(112, 88, "NO", FONT_BLACK);

    while (1) {
        VBlankIntrWait();
        if (menu_update(&menu)) return menu.cursor == 0 ? level : SCENE_TITLE;
        ++frame;
    }
    return 0;
}
