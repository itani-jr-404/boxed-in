#include <stdlib.h>
#include "bot.h"


static LineSet bit(int line)
{
    return (LineSet)1 << line;
}

Bot *createBot(void)
{
    Bot *bot;
    int r, c, box, i, k;

    bot = malloc(sizeof(Bot));
    if (bot == NULL) {
        return NULL;
    }

    for (i = 0; i < LINE_COUNT; i++) {
        bot->lineBoxes[i][0] = -1;
        bot->lineBoxes[i][1] = -1;
    }
    for (r = 0; r < BOX_ROWS; r++) {
        for (c = 0; c < BOX_COLS; c++) {
            box = r * BOX_COLS + c;
            bot->boxLines[box][0] = r * BOX_COLS + c;
            bot->boxLines[box][1] = (r + 1) * BOX_COLS + c;
            bot->boxLines[box][2] = H_LINES + r * (BOX_COLS + 1) + c;
            bot->boxLines[box][3] = H_LINES + r * (BOX_COLS + 1) + c + 1;
            for (k = 0; k < 4; k++) {
                i = bot->boxLines[box][k];
                if (bot->lineBoxes[i][0] == -1) {
                    bot->lineBoxes[i][0] = box;
                } else {
                    bot->lineBoxes[i][1] = box;
                }
            }
        }
    }

    return bot;
}

void freeBot(Bot *bot)
{
    free(bot);
}

static LineSet readBoard(const Board *board)
{
    LineSet drawn = 0;
    int r, c;

    for (r = 0; r <= BOX_ROWS; r++) {
        for (c = 0; c < BOX_COLS; c++) {
            if (board->hLines[r][c]) {
                drawn |= bit(r * BOX_COLS + c);
            }
        }
    }
    for (r = 0; r < BOX_ROWS; r++) {
        for (c = 0; c <= BOX_COLS; c++) {
            if (board->vLines[r][c]) {
                drawn |= bit(H_LINES + r * (BOX_COLS + 1) + c);
            }
        }
    }
    return drawn;
}

static void lineToDots(int line, int *r1, int *c1, int *r2, int *c2)
{
    if (line < H_LINES) {
        *r1 = line / BOX_COLS;
        *c1 = line % BOX_COLS;
        *r2 = *r1;
        *c2 = *c1 + 1;
    } else {
        line -= H_LINES;
        *r1 = line / (BOX_COLS + 1);
        *c1 = line % (BOX_COLS + 1);
        *r2 = *r1 + 1;
        *c2 = *c1;
    }
}

static int countSides(const Bot *bot, LineSet drawn, int box)
{
    int k;
    int sides = 0;

    for (k = 0; k < 4; k++) {
        if (drawn & bit(bot->boxLines[box][k])) {
            sides++;
        }
    }
    return sides;
}

/* drawn already includes line */
static int boxesClosed(const Bot *bot, LineSet drawn, int line)
{
    int k, box;
    int closed = 0;

    for (k = 0; k < 2; k++) {
        box = bot->lineBoxes[line][k];
        if (box != -1 && countSides(bot, drawn, box) == 4) {
            closed++;
        }
    }
    return closed;
}

/* a line is safe if it does not give a box its third side */
static int isSafe(const Bot *bot, LineSet drawn, int line)
{
    int k, box;

    for (k = 0; k < 2; k++) {
        box = bot->lineBoxes[line][k];
        if (box != -1 && countSides(bot, drawn, box) >= 2) {
            return 0;
        }
    }
    return 1;
}

/* how many boxes the other player gets in a row after we draw line */
static int boxesGiven(const Bot *bot, LineSet drawn, int line)
{
    int box, k;
    int missing = 0;
    int given = 0;
    int found = 1;

    drawn |= bit(line);
    while (found) {
        found = 0;
        for (box = 0; box < BOX_COUNT; box++) {
            if (countSides(bot, drawn, box) != 3) {
                continue;
            }
            for (k = 0; k < 4; k++) {
                if (!(drawn & bit(bot->boxLines[box][k]))) {
                    missing = bot->boxLines[box][k];
                }
            }
            drawn |= bit(missing);
            given += boxesClosed(bot, drawn, missing);
            found = 1;
        }
    }
    return given;
}

/* take a box if there is one, else a safe line, else the smallest gift */
static int quickMove(const Bot *bot, LineSet drawn)
{
    int safe[LINE_COUNT];
    int line, count, given;
    int best = -1;
    int bestGiven = BOX_COUNT + 1;

    for (line = 0; line < LINE_COUNT; line++) {
        if (!(drawn & bit(line))
            && boxesClosed(bot, drawn | bit(line), line) > 0) {
            return line;
        }
    }

    count = 0;
    for (line = 0; line < LINE_COUNT; line++) {
        if (!(drawn & bit(line)) && isSafe(bot, drawn, line)) {
            safe[count] = line;
            count++;
        }
    }
    if (count > 0) {
        return safe[rand() % count];
    }

    for (line = 0; line < LINE_COUNT; line++) {
        if (drawn & bit(line)) {
            continue;
        }
        given = boxesGiven(bot, drawn, line);
        if (given < bestGiven) {
            bestGiven = given;
            best = line;
        }
    }
    return best;
}

void chooseMove(Bot *bot, const Board *board, int *r1, int *c1, int *r2,
                int *c2)
{
    int line;

    line = quickMove(bot, readBoard(board));
    lineToDots(line, r1, c1, r2, c2);
}
