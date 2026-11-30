#ifndef BOT_H
#define BOT_H

#include "board.h"

#define BOX_COUNT (BOX_ROWS * BOX_COLS)
#define H_LINES ((BOX_ROWS + 1) * BOX_COLS)
#define LINE_COUNT (H_LINES + BOX_ROWS * (BOX_COLS + 1))

typedef unsigned long long LineSet; /* bit i is set if line i is drawn */

typedef struct {
    int boxLines[BOX_COUNT][4];   /* the 4 lines around each box */
    int lineBoxes[LINE_COUNT][2]; /* the boxes next to each line, -1 if none */
} Bot;

Bot *createBot(void);
void freeBot(Bot *bot);
void chooseMove(Bot *bot, const Board *board, int *r1, int *c1, int *r2,
                int *c2);

#endif
