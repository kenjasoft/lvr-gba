/*
 * audio.c - sound.
 */

#include "audio.h"
#include "game.h"

void audio_init(void)
{
    REG_SNDSTAT = SSTAT_ENABLE;
    REG_SNDDMGCNT = SDMG_BUILD_LR(SDMG_SQR1, 7);
    REG_SNDDSCNT = SDS_DMG100;
    REG_SND1SWEEP = SSW_OFF;
    REG_SND1CNT = SSQR_ENV_BUILD(12, 0, 1) | SSQR_DUTY1_2;
}

/* Jingle notes, played when the countdown reaches 25, 17, 9 and 1. */
static int jingle_note(unsigned int countdown, bool ending)
{
    static const int start[4] = {NOTE_D, NOTE_C, NOTE_E, NOTE_F};
    static const int end[4] = {NOTE_F, NOTE_E, NOTE_C, NOTE_D};

    switch (countdown) {
        case 25: return ending ? end[0] : start[0];
        case 17: return ending ? end[1] : start[1];
        case 9: return ending ? end[2] : start[2];
        case 1: return ending ? end[3] : start[3];
        default: return -1;
    }
}

void jingleHandler(unsigned int timeLimit, int octave)
{
    int note;

    if (startJingleTimer > 0 && timer < timeLimit) {
        note = jingle_note(startJingleTimer, false);
        if (note >= 0) play_note(note, octave);
        --startJingleTimer;
    } else if (endJingleTimer > 0 && timer == 0) {
        note = jingle_note(endJingleTimer, true);
        if (note >= 0) play_note(note, octave);
        --endJingleTimer;
    }
}
