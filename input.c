#include <stdio.h>
#include <string.h>
#include "input.h"

#define LINE_SIZE 100

/* reads one line into line, returns INPUT_OK, INPUT_BAD or INPUT_END */
static int readLine(char *line)
{
    int ch;

    if (fgets(line, LINE_SIZE, stdin) == NULL) {
        return INPUT_END;
    }

    /* drop the rest of a line that was too long for the buffer */
    if (strchr(line, '\n') == NULL) {
        ch = getchar();
        while (ch != '\n' && ch != EOF) {
            ch = getchar();
        }
        return INPUT_BAD;
    }
    return INPUT_OK;
}

int readMove(int *r1, int *c1, int *r2, int *c2)
{
    char line[LINE_SIZE] = "";
    char extra[2];
    int status;

    status = readLine(line);
    if (status != INPUT_OK) {
        return status;
    }
    if (sscanf(line, "%d %d %d %d %1s", r1, c1, r2, c2, extra) != 4) {
        return INPUT_BAD;
    }
    return INPUT_OK;
}

int readChoice(int *choice)
{
    char line[LINE_SIZE] = "";
    char extra[2];
    int status;

    status = readLine(line);
    if (status != INPUT_OK) {
        return status;
    }
    if (sscanf(line, "%d %1s", choice, extra) != 1) {
        return INPUT_BAD;
    }
    return INPUT_OK;
}

/* reads one word, like an IP address, of at most WORD_SIZE - 1 characters */
int readWord(char word[WORD_SIZE])
{
    char line[LINE_SIZE] = "";
    char extra[2];
    int status;

    status = readLine(line);
    if (status != INPUT_OK) {
        return status;
    }
    if (strlen(line) > WORD_SIZE || sscanf(line, "%39s %1s", word, extra) != 1) {
        return INPUT_BAD;
    }
    return INPUT_OK;
}
