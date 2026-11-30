#include <stdlib.h>
#include "bot.h"

#define UNKNOWN 127
#define SAFE_LIMIT 24

static int searchValue(Bot *bot, LineSet drawn, unsigned long index);

static LineSet bit(int line)
{
    return (LineSet)1 << line;
}

Bot *createBot(int searchLimit)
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

    bot->searchLimit = searchLimit;
    bot->searchCount = 0;
    bot->searchLines = NULL;
    bot->results = NULL;
    return bot;
}

void freeBot(Bot *bot)
{
    if (bot == NULL) {
        return;
    }
    free(bot->searchLines);
    free(bot->results);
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

/* 1 if the player to move can make the last safe move, so that the other
   player is the first one who has to give boxes away */
static int winsSafeGame(const Bot *bot, LineSet drawn, const int safe[],
                        int count, unsigned long index, char *seen)
{
    int i;
    int result = 2;

    if (seen[index] != 0) {
        return seen[index] == 1;
    }
    for (i = 0; i < count && result == 2; i++) {
        if (!(index & (1UL << i)) && isSafe(bot, drawn, safe[i])
            && !winsSafeGame(bot, drawn | bit(safe[i]), safe, count,
                             index | (1UL << i), seen)) {
            result = 1;
        }
    }
    seen[index] = result;
    return result == 1;
}

/* picks a safe line that lets us make the last safe move, if we can */
static int safeMove(const Bot *bot, LineSet drawn, const int safe[], int count)
{
    int good[LINE_COUNT];
    char *seen;
    int i, goodCount = 0;

    if (bot->searchLimit == 0 || count > SAFE_LIMIT) {
        return safe[rand() % count];
    }
    seen = calloc(1UL << count, 1);
    if (seen == NULL) {
        return safe[rand() % count];
    }

    for (i = 0; i < count; i++) {
        if (!winsSafeGame(bot, drawn | bit(safe[i]), safe, count, 1UL << i,
                          seen)) {
            good[goodCount] = safe[i];
            goodCount++;
        }
    }
    free(seen);
    if (goodCount > 0) {
        return good[rand() % goodCount];
    }
    return safe[rand() % count];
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
        return safeMove(bot, drawn, safe, count);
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

/* boxes we win minus boxes the other player wins if we play searchLines[i]
   and both sides play perfectly after that */
static int moveValue(Bot *bot, LineSet drawn, unsigned long index, int i)
{
    int line, closed;

    line = bot->searchLines[i];
    drawn |= bit(line);
    index |= 1UL << i;
    closed = boxesClosed(bot, drawn, line);
    if (closed > 0) {
        return closed + searchValue(bot, drawn, index);
    }
    return -searchValue(bot, drawn, index);
}

static int searchValue(Bot *bot, LineSet drawn, unsigned long index)
{
    int i, value;
    int best = -BOX_COUNT - 1;

    if (bot->results[index] != UNKNOWN) {
        return bot->results[index];
    }
    if (index == (1UL << bot->searchCount) - 1) {
        return 0;
    }

    for (i = 0; i < bot->searchCount; i++) {
        if (index & (1UL << i)) {
            continue;
        }
        value = moveValue(bot, drawn, index, i);
        if (value > best) {
            best = value;
        }
    }
    bot->results[index] = best;
    return best;
}

static int startSearch(Bot *bot, LineSet drawn)
{
    unsigned long size, j;
    int line, count = 0;

    for (line = 0; line < LINE_COUNT; line++) {
        if (!(drawn & bit(line))) {
            count++;
        }
    }

    size = 1UL << count;
    bot->searchLines = malloc(count * sizeof(int));
    bot->results = malloc(size);
    if (bot->searchLines == NULL || bot->results == NULL) {
        free(bot->searchLines);
        free(bot->results);
        bot->searchLines = NULL;
        bot->results = NULL;
        return 0;
    }

    bot->searchCount = 0;
    for (line = 0; line < LINE_COUNT; line++) {
        if (!(drawn & bit(line))) {
            bot->searchLines[bot->searchCount] = line;
            bot->searchCount++;
        }
    }
    for (j = 0; j < size; j++) {
        bot->results[j] = UNKNOWN;
    }
    return 1;
}

static int searchMove(Bot *bot, LineSet drawn)
{
    unsigned long index = 0;
    int i, value, closed;
    int best = -1;
    int bestValue = -BOX_COUNT - 1;
    int bestClosed = 0;

    for (i = 0; i < bot->searchCount; i++) {
        if (drawn & bit(bot->searchLines[i])) {
            index |= 1UL << i;
        }
    }
    for (i = 0; i < bot->searchCount; i++) {
        if (index & (1UL << i)) {
            continue;
        }
        value = moveValue(bot, drawn, index, i);
        closed = boxesClosed(bot, drawn | bit(bot->searchLines[i]),
                             bot->searchLines[i]);
        /* on a tie take the box now, so we never seem to skip a free box */
        if (value > bestValue || (value == bestValue && closed > bestClosed)) {
            bestValue = value;
            bestClosed = closed;
            best = bot->searchLines[i];
        }
    }
    return best;
}

void chooseMove(Bot *bot, const Board *board, int *r1, int *c1, int *r2,
                int *c2)
{
    LineSet drawn;
    int line, left = 0;

    drawn = readBoard(board);
    for (line = 0; line < LINE_COUNT; line++) {
        if (!(drawn & bit(line))) {
            left++;
        }
    }

    if (bot->results == NULL && left <= bot->searchLimit) {
        startSearch(bot, drawn);
    }
    if (bot->results != NULL) {
        line = searchMove(bot, drawn);
    } else {
        line = quickMove(bot, drawn);
    }
    lineToDots(line, r1, c1, r2, c2);
}
