#include <stdio.h>
#include <stdlib.h>
#include "../board.h"
#include "../bot.h"

/* Plays the hard bot against a greedy player (takes boxes, plays safe
   lines, gives away as few boxes as it can, but never searches).
   Usage: ./botmatch [games] */

static int playGame(Bot *players[2], int first, int scores[2])
{
    Board *board;
    int r1, c1, r2, c2;
    int current, gained;

    board = createBoard(BOX_ROWS, BOX_COLS);
    if (board == NULL) {
        return 0;
    }
    scores[0] = 0;
    scores[1] = 0;
    current = first;

    while (!isBoardFull(board)) {
        chooseMove(players[current], board, &r1, &c1, &r2, &c2);
        if (checkMove(board, r1, c1, r2, c2) != MOVE_OK) {
            printf("Invalid bot move %d %d %d %d\n", r1, c1, r2, c2);
            freeBoard(board);
            return 0;
        }
        gained = drawLine(board, r1, c1, r2, c2, current == 0 ? 'H' : 'G');
        scores[current] += gained;
        if (gained == 0) {
            current = 1 - current;
        }
    }
    freeBoard(board);
    return 1;
}

int main(int argc, char *argv[])
{
    Bot *players[2];
    int scores[2];
    int games, i;
    int wins = 0, losses = 0, ties = 0, boxes = 0;

    games = argc > 1 ? atoi(argv[1]) : 20;

    for (i = 0; i < games; i++) {
        players[0] = createBot(SEARCH_LIMIT);
        players[1] = createBot(0);
        if (players[0] == NULL || players[1] == NULL
            || !playGame(players, i % 2, scores)) {
            freeBot(players[0]);
            freeBot(players[1]);
            return 1;
        }
        freeBot(players[0]);
        freeBot(players[1]);

        boxes += scores[0];
        if (scores[0] > scores[1]) {
            wins++;
        } else if (scores[0] < scores[1]) {
            losses++;
        } else {
            ties++;
        }
        printf("Game %d (%s first): hard bot %d, greedy %d\n", i + 1,
               i % 2 == 0 ? "hard bot" : "greedy", scores[0], scores[1]);
    }
    printf("Hard bot: %d wins, %d losses, %d ties, %.1f boxes per game\n",
           wins, losses, ties, games > 0 ? (double)boxes / games : 0.0);
    return 0;
}
