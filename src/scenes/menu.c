/*
 * menu.c - the two-option menu.
 */

#include "menu.h"
#include "../audio.h"
#include "../hud.h"

void menu_init(Menu *menu, const MenuLayout *layout)
{
    menu->layout = layout;
    menu->cursor = 0;
    menu->blink = true;
}

static void erase_arrows(const MenuLayout *l, unsigned int option)
{
    se_clrs(l->leftX[option], l->y[option], "<", FONT_BLUE_BLUE);
    se_clrs(l->rightX[option], l->y[option], ">", FONT_RED_RED);
}

bool menu_update(Menu *menu)
{
    const MenuLayout *l = menu->layout;

    key_poll();
    if (key_hit(KEY_L) && !key_hit(KEY_R) && menu->cursor == 1) {
        erase_arrows(l, 1);
        menu->cursor = 0;
        menu->blink = false;
        sfx_player(LAPIS, 2);
    } else if (!key_hit(KEY_L) && key_hit(KEY_R) && menu->cursor == 0) {
        erase_arrows(l, 0);
        menu->cursor = 1;
        menu->blink = false;
        sfx_player(RUBY, 2);
    } else if (key_hit(KEY_START)) {
        sfx_confirm();
        return true;
    }

    /* Blink: every 8 frames, alternately erase and draw the arrows. */
    if ((frame & 7) == 0) {
        unsigned int c = menu->cursor;
        if (menu->blink) {
            erase_arrows(l, c);
        } else {
            se_puts(l->leftX[c], l->y[c], "<", FONT_BLUE_BLUE);
            se_puts(l->rightX[c], l->y[c], ">", FONT_RED_RED);
        }
        menu->blink = !menu->blink;
    }
    return false;
}
