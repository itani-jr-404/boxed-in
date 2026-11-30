#include <stdio.h>
#include "game.h"
#include "input.h"

/* returns MODE_TWO_PLAYERS, MODE_BOT, or 0 if the input ended */
static int askMode(void)
{
    int choice;
    int status;

    printf("Dots and Boxes\n");
    printf("1. Two players\n");
    printf("2. Play against the bot\n");
    while (1) {
        printf("Choose 1 or 2:\n");
        status = readChoice(&choice);
        if (status == INPUT_END) {
            return 0;
        }
        if (status == INPUT_OK
            && (choice == MODE_TWO_PLAYERS || choice == MODE_BOT)) {
            return choice;
        }
        printf("Invalid choice.\n");
    }
}

int main(void)
{
    Game game;
    int finished;
    int mode;
    int ch;

    do {
        /* clear the screen so the game is the first thing shown on the VM */
        printf("\033[H\033[J");

        mode = askMode();
        if (mode == 0) {
            break;
        }
        if (!initGame(&game, mode)) {
            printf("Error: could not create the game.\n");
            return 1;
        }
        finished = runGame(&game);
        endGame(&game);

        if (finished) {
            printf("Press Enter to play again.\n");
            ch = getchar();
            while (ch != '\n' && ch != EOF) {
                ch = getchar();
            }
            finished = ch != EOF;
        }
    } while (finished);

    return 0;
}
