#ifndef COMMON_H
#define COMMON_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/sem.h>

#define SHM_KEY    0x1234
#define SEM_KEY    0x1235
#define MSG_SIZE   128
#define TIME_SIZE  32
#define SEM_LOCK   0
#define DIR_SEND   0
#define DIR_RECV   1

typedef struct {
    char time[TIME_SIZE];
    int dir;
    char message[MSG_SIZE];
} msg_t;

typedef struct {
    int   has_msg;
    msg_t msg;
} shm_chat_t;

#endif

