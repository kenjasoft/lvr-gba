/*
 * audio.h - sound. The game only uses square-wave channel 1.
 */

#ifndef LVR_AUDIO_H
#define LVR_AUDIO_H

#include <tonc.h>

void audio_init(void);

/* Restart channel 1 with a new note. */
static inline void play_note(int note, int octave)
{
    REG_SND1FREQ = SFREQ_RESET | SND_RATE(note, octave);
}

/* Menu and score blips: L/player 1 is E, R/player 2 is F, START is G. */
static inline void sfx_player(int player, int octave)
{
    play_note(player == 0 ? NOTE_E : NOTE_F, octave);
}

static inline void sfx_confirm(void)
{
    play_note(NOTE_G, 2);
}

/*
 * The four-note jingle at the start (D C E F) and end (F E C D) of a level.
 * Call once per frame. startJingleTimer / endJingleTimer count down from 25.
 */
void jingleHandler(unsigned int timeLimit, int octave);

#endif
