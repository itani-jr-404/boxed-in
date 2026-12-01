#include <stdio.h>
#include "game.h"
#include "input.h"

#define STARS "*********************************************************************"

static char playerName(int player)
{
    return player == 0 ? 'A' : 'B';
}

/* "Player A", "Player B" or "The bot" */
static const char *playerLabel(const Game *game, int player)
{
    if (player == 1 && game->bot != NULL) {
        return "The bot";
    }
    return player == 0 ? "Player A" : "Player B";
}

static void printScores(const Game *game)
{
    printf("%s\n", STARS);
    printf("Player A score: %d\n", game->scores[0]);
    if (game->bot != NULL) {
        printf("Bot (B) score: %d\n", game->scores[1]);
    } else {
        printf("Player B score: %d\n", game->scores[1]);
    }
    printf("%s\n", STARS);
}

static void printMoveError(int error)
{
    if (error == MOVE_OUT_OF_RANGE) {
        printf("Invalid move: rows go from 0 to %d and columns from 0 to %d.\n",
               BOX_ROWS, BOX_COLS);
    } else if (error == MOVE_NOT_ADJACENT) {
        printf("Invalid move: the two dots must be next to each other.\n");
    } else if (error == MOVE_TAKEN) {
        printf("Invalid move: that line is already drawn.\n");
    }
}

static void printWinner(const Game *game)
{
    printf("Game over!\n");
    if (game->scores[0] > game->scores[1]) {
        printf("%s wins with %d boxes.\n", playerLabel(game, 0),
               game->scores[0]);
    } else if (game->scores[1] > game->scores[0]) {
        printf("%s wins with %d boxes.\n", playerLabel(game, 1),
               game->scores[1]);
    } else {
        printf("It's a tie, %d boxes each.\n", game->scores[0]);
    }
    if (game->net != NULL && game->scores[0] != game->scores[1]) {
        if (game->scores[game->me] > game->scores[1 - game->me]) {
            printf("You win!\n");
        } else {
            printf("You lose.\n");
        }
    }
}

int initGame(Game *game, int mode)
{
    game->board = createBoard(BOX_ROWS, BOX_COLS);
    game->bot = NULL;
    game->net = NULL;
    game->me = 0;
    game->scores[0] = 0;
    game->scores[1] = 0;
    game->current = 0;
    if (game->board == NULL) {
        return 0;
    }
    if (mode == MODE_BOT) {
        game->bot = createBot(SEARCH_LIMIT);
        if (game->bot == NULL) {
            endGame(game);
            return 0;
        }
    }
    return 1;
}

int runGame(Game *game)
{
    int r1, c1, r2, c2;
    int status, gained;

    printBoard(game->board);
    while (!isBoardFull(game->board)) {
        if (game->current == 1 && game->bot != NULL) {
            chooseMove(game->bot, game->board, &r1, &c1, &r2, &c2);
            printf("The bot draws a line from %d %d to %d %d\n",
                   r1, c1, r2, c2);
        } else if (game->net != NULL && game->current != game->me) {
            printf("Waiting for player %c's move...\n",
                   playerName(game->current));
            fflush(stdout);
            if (!waitMove(game->net, &r1, &c1, &r2, &c2)) {
                printf("The other player left the game.\n");
                return 0;
            }
            printf("Player %c draws a line from %d %d to %d %d\n",
                   playerName(game->current), r1, c1, r2, c2);
        } else {
            printf("Player %c's turn. Enter the row and column of the first "
                   "dot (e.g., A0 -> 0 0) and second dot:\n",
                   playerName(game->current));

            status = readMove(&r1, &c1, &r2, &c2);
            if (status == INPUT_END) {
                printf("\nNo more input, the game was stopped.\n");
                return 0;
            }
            if (status == INPUT_BAD) {
                printf("Invalid input: enter 4 numbers, for example 0 0 0 1\n");
                continue;
            }
        }

        status = checkMove(game->board, r1, c1, r2, c2);
        if (status != MOVE_OK) {
            printMoveError(status);
            if (game->current == 1 && game->bot != NULL) {
                return 0; /* the bot would pick the same line again */
            }
            if (game->net != NULL && game->current != game->me) {
                printf("The other player sent a wrong move.\n");
                return 0;
            }
            continue;
        }
        if (game->net != NULL && game->current == game->me
            && !sendMove(game->net, r1, c1, r2, c2)) {
            printf("Lost the connection to the other player.\n");
            return 0;
        }

        gained = drawLine(game->board, r1, c1, r2, c2,
                          playerName(game->current));
        game->scores[game->current] += gained;

        /* a player who completes a box plays again */
        if (gained == 0) {
            game->current = 1 - game->current;
        }

        printScores(game);
        printBoard(game->board);
    }
    printWinner(game);
    return 1;
}

void endGame(Game *game)
{
    freeBoard(game->board);
    freeBot(game->bot);
    closeNet(game->net);
    game->board = NULL;
    game->bot = NULL;
    game->net = NULL;
}
