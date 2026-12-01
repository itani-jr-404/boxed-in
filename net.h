#ifndef NET_H
#define NET_H

#include <pthread.h>

#define NET_PORT 5000

typedef struct {
    int fd;
    pthread_t reader;      /* reads the other player's moves */
    pthread_mutex_t lock;  /* protects the fields below */
    int hasMove;           /* 1 if move holds a move not taken yet */
    int move[4];
    int closed;            /* 1 once the connection is closed */
} Net;

Net *hostGame(void);
Net *joinGame(const char *ip);
int sendMove(Net *net, int r1, int c1, int r2, int c2);
int waitMove(Net *net, int *r1, int *c1, int *r2, int *c2);
void closeNet(Net *net);

#endif
