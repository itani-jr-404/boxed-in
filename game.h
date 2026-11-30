#ifndef GAME_H
#define GAME_H

#include "board.h"
#include "bot.h"

#define MODE_TWO_PLAYERS 1
#define MODE_BOT 2

typedef struct {
    Board *board;
    Bot *bot;    /* NULL in a two-player game, else it plays as B */
    int scores[2];
    int current; /* 0 for player A, 1 for player B */
} Game;

int initGame(Game *game, int mode);
int runGame(Game *game);
void endGame(Game *game);

#endif
