/*
 * game.c - shared state and helpers.
 */

#include "game.h"

OBJ_ATTR oamBuffer[128];
Player players[2];
char hudStrings[3][8];

unsigned long frame = 0;
unsigned int timer = 0;
unsigned int screenX = 0;
unsigned int seed = 1234567;
unsigned int startJingleTimer = 0;
unsigned int endJingleTimer = 0;
bool keyEnable = false;
bool levelEnd = false;

const unsigned int *tournamentOrder;
unsigned int tournamentRound = 0;
unsigned int lapisTournamentScore = 0;
unsigned int rubyTournamentScore = 0;

int getRan(int factor)
{
    sqran(++seed + (frame * factor));
    return qran();
}

void initPlayer(Player *player, OBJ_ATTR *objAttr, int x, int y, unsigned int type)
{
    player->objAttr = objAttr;
    player->x = x;
    player->y = y;
    player->type = type;
    player->facing = 0;
    player->startFrame = 0;
    player->cursorFrame = 0;
    player->score = 0;
    player->hitTimer = 0;
    player->dx = 0;
    player->dy = 0;
}
