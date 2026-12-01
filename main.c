#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <signal.h>
#include "game.h"
#include "input.h"

/* asks for a number from 1 to last, returns 0 if the input ended */
static int askNumber(int last)
{
    int choice;
    int status;

    while (1) {
        printf("Choose 1 to %d:\n", last);
        status = readChoice(&choice);
        if (status == INPUT_END) {
            return 0;
        }
        if (status == INPUT_OK && choice >= 1 && choice <= last) {
            return choice;
        }
        printf("Invalid choice.\n");
    }
}

/* returns MODE_TWO_PLAYERS, MODE_BOT, MODE_NETWORK, or 0 if the input ended */
static int askMode(void)
{
    printf("Dots and Boxes\n");
    printf("1. Two players\n");
    printf("2. Play against the bot\n");
    printf("3. Play over the network\n");
    return askNumber(3);
}

/* hosts or joins a network game, sets *me to 0 (A) or 1 (B) */
static Net *askNetwork(int *me)
{
    char ip[WORD_SIZE];
    int status;

    printf("1. Host a game (you are player A)\n");
    printf("2. Join a game (you are player B)\n");
    status = askNumber(2);
    if (status == 0) {
        return NULL;
    }
    if (status == 1) {
        *me = 0;
        return hostGame();
    }

    *me = 1;
    printf("Enter the IP address of the host, for example 192.168.64.5:\n");
    status = readWord(ip);
    while (status == INPUT_BAD) {
        printf("Invalid address, try again:\n");
        status = readWord(ip);
    }
    if (status == INPUT_END) {
        return NULL;
    }
    return joinGame(ip);
}

int main(void)
{
    Game game;
    int finished;
    int mode;
    int ch;

    /* writing to a closed connection should fail, not stop the program */
    signal(SIGPIPE, SIG_IGN);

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
        finished = 1;
        if (mode == MODE_NETWORK) {
            game.net = askNetwork(&game.me);
            if (game.net == NULL) {
                printf("Could not start the network game.\n");
            }
        }
        if (mode != MODE_NETWORK || game.net != NULL) {
            finished = runGame(&game);
        }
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
