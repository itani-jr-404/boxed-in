#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include "net.h"

#define BUFFER_SIZE 256

static void pause50ms(void)
{
    struct timespec wait;

    wait.tv_sec = 0;
    wait.tv_nsec = 50000000;
    nanosleep(&wait, NULL);
}

/* puts a move in the shared slot, waiting while the last one is not taken.
   If the game is closing the move is dropped. */
static void storeMove(Net *net, const int move[4])
{
    int stored = 0;
    int i;

    while (!stored) {
        pthread_mutex_lock(&net->lock);
        if (net->closed) {
            stored = 1;
        } else if (!net->hasMove) {
            for (i = 0; i < 4; i++) {
                net->move[i] = move[i];
            }
            net->hasMove = 1;
            stored = 1;
        }
        pthread_mutex_unlock(&net->lock);
        if (!stored) {
            pause50ms();
        }
    }
}

/* thread: reads lines like "MOVE 0 0 0 1" until the connection closes */
static void *readMoves(void *arg)
{
    Net *net = arg;
    char buffer[BUFFER_SIZE];
    char *start, *end;
    int used = 0;
    int move[4];
    ssize_t bytes;

    while (1) {
        bytes = read(net->fd, buffer + used, BUFFER_SIZE - 1 - used);
        if (bytes <= 0) {
            break;
        }
        used += bytes;
        buffer[used] = '\0';

        start = buffer;
        end = strchr(start, '\n');
        while (end != NULL) {
            *end = '\0';
            if (sscanf(start, "MOVE %d %d %d %d", &move[0], &move[1],
                       &move[2], &move[3]) == 4) {
                storeMove(net, move);
            }
            start = end + 1;
            end = strchr(start, '\n');
        }
        used = strlen(start);
        memmove(buffer, start, used + 1);
        if (used == BUFFER_SIZE - 1) {
            used = 0; /* a line this long is not a move, drop it */
        }
    }

    pthread_mutex_lock(&net->lock);
    net->closed = 1;
    pthread_mutex_unlock(&net->lock);
    return NULL;
}

static Net *startNet(int fd)
{
    Net *net;

    net = malloc(sizeof(Net));
    if (net == NULL) {
        close(fd);
        return NULL;
    }
    net->fd = fd;
    net->hasMove = 0;
    net->closed = 0;
    pthread_mutex_init(&net->lock, NULL);

    if (pthread_create(&net->reader, NULL, readMoves, net) != 0) {
        printf("Error: could not start the network thread.\n");
        pthread_mutex_destroy(&net->lock);
        close(fd);
        free(net);
        return NULL;
    }
    return net;
}

/* waits for the other player to connect, this machine plays A */
Net *hostGame(void)
{
    struct sockaddr_in address;
    socklen_t length = sizeof(address);
    int serverFd, playerFd;
    int yes = 1;

    serverFd = socket(AF_INET, SOCK_STREAM, 0);
    if (serverFd < 0) {
        perror("socket failed");
        return NULL;
    }
    /* lets us host again right after a game without waiting */
    setsockopt(serverFd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));

    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_port = htons(NET_PORT);

    if (bind(serverFd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("bind failed");
        close(serverFd);
        return NULL;
    }
    if (listen(serverFd, 1) < 0) {
        perror("listen failed");
        close(serverFd);
        return NULL;
    }

    printf("Waiting for player B to join on port %d...\n", NET_PORT);
    printf("(find this machine's address with: ip addr)\n");
    fflush(stdout);
    playerFd = accept(serverFd, (struct sockaddr *)&address, &length);
    close(serverFd);
    if (playerFd < 0) {
        perror("accept failed");
        return NULL;
    }
    printf("Player B joined from %s.\n", inet_ntoa(address.sin_addr));
    return startNet(playerFd);
}

/* connects to the machine hosting the game, this machine plays B */
Net *joinGame(const char *ip)
{
    struct sockaddr_in address;
    int fd;

    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_port = htons(NET_PORT);
    if (inet_pton(AF_INET, ip, &address.sin_addr) <= 0) {
        printf("Invalid address: %s\n", ip);
        return NULL;
    }

    fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) {
        perror("socket failed");
        return NULL;
    }
    if (connect(fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("connection failed");
        close(fd);
        return NULL;
    }
    printf("Connected to %s.\n", ip);
    return startNet(fd);
}

int sendMove(Net *net, int r1, int c1, int r2, int c2)
{
    char line[BUFFER_SIZE];
    int length, sent = 0;
    ssize_t bytes;

    length = snprintf(line, BUFFER_SIZE, "MOVE %d %d %d %d\n",
                      r1, c1, r2, c2);
    while (sent < length) {
        bytes = write(net->fd, line + sent, length - sent);
        if (bytes <= 0) {
            return 0;
        }
        sent += bytes;
    }
    return 1;
}

/* returns 1 with the other player's move, or 0 if they left */
int waitMove(Net *net, int *r1, int *c1, int *r2, int *c2)
{
    int result = -1;

    while (result == -1) {
        pthread_mutex_lock(&net->lock);
        if (net->hasMove) {
            *r1 = net->move[0];
            *c1 = net->move[1];
            *r2 = net->move[2];
            *c2 = net->move[3];
            net->hasMove = 0;
            result = 1;
        } else if (net->closed) {
            result = 0;
        }
        pthread_mutex_unlock(&net->lock);
        if (result == -1) {
            pause50ms();
        }
    }
    return result;
}

void closeNet(Net *net)
{
    if (net == NULL) {
        return;
    }
    pthread_mutex_lock(&net->lock);
    net->closed = 1;
    pthread_mutex_unlock(&net->lock);

    /* makes the reader's read() return so the thread can end */
    shutdown(net->fd, SHUT_RDWR);
    pthread_join(net->reader, NULL);
    close(net->fd);
    pthread_mutex_destroy(&net->lock);
    free(net);
}
