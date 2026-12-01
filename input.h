#ifndef INPUT_H
#define INPUT_H

#define INPUT_OK 0
#define INPUT_BAD 1
#define INPUT_END 2

#define WORD_SIZE 40

int readMove(int *r1, int *c1, int *r2, int *c2);
int readChoice(int *choice);
int readWord(char word[WORD_SIZE]);

#endif
