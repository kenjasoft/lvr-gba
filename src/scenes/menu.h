/*
 * menu.h - the two-option menu used by the title screen and "TRY AGAIN?".
 *
 * L picks the first option, R the second, START confirms. The selected
 * option is framed by a blinking blue "<" and red ">".
 */

#ifndef LVR_MENU_H
#define LVR_MENU_H

#include "../game.h"

typedef struct {
    unsigned int leftX[2];    /* "<" x position for option 0 and 1 */
    unsigned int rightX[2];   /* ">" x position */
    unsigned int y[2];        /* row of option 0 and 1 */
} MenuLayout;

typedef struct {
    const MenuLayout *layout;
    unsigned int cursor;      /* 0 or 1 */
    bool blink;               /* arrows are visible and get erased next */
} Menu;

void menu_init(Menu *menu, const MenuLayout *layout);

/*
 * Poll the keys and handle one frame of the menu. Returns true when START
 * was pressed (the confirm sound has played); the choice is menu->cursor.
 */
bool menu_update(Menu *menu);

#endif
