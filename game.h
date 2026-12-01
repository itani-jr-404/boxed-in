#ifndef GAME_H
#define GAME_H

#include "board.h"
#include "bot.h"
#include "net.h"

#define MODE_TWO_PLAYERS 1
#define MODE_BOT 2
#define MODE_NETWORK 3

typedef struct {
    Board *board;
    Bot *bot;    /* NULL unless playing against the bot, which plays B */
    Net *net;    /* NULL unless playing over the network */
    int me;      /* over the network: 0 if this machine plays A, 1 for B */
    int scores[2];
    int current; /* 0 for player A, 1 for player B */
} Game;

int initGame(Game *game, int mode);
int runGame(Game *game);
void endGame(Game *game);

#endif
