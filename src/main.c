/*
 * main.c - hardware setup and the scene loop.
 *
 * Each scene function returns the next scene (SCENE_TITLE or a level
 * number). Some scenes call the next scene directly instead (for example
 * level select starts the chosen level); those calls skip the extra
 * VBlankIntrWait() below, and the game's frame timing depends on that.
 */

#include "audio.h"
#include "game.h"

int main(void)
{
    irq_init(0);
    irq_add(II_VBLANK, 0);
    txt_init_std();
    audio_init();

    int scene = introTitleScreen();
    while (1) {
        VBlankIntrWait();
        scene = (scene == SCENE_TITLE ? titleScreen() : runLevel(scene));
    }
    return 0;
}
