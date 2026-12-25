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

#define SHM_KEY        0x1234
#define SEM_KEY        0x1235
#define MSG_SIZE       128
#define TIME_SIZE      32
#define SEM_COUNT      4

#define SEM_S2C_EMPTY  0
#define SEM_S2C_FULL   1
#define SEM_C2S_EMPTY  2
#define SEM_C2S_FULL   3

#define DIR_SEND       0
#define DIR_RECV       1

typedef struct {
    char time[TIME_SIZE];
    int  dir;
    char message[MSG_SIZE];
} msg_t;

typedef struct {
    msg_t s_to_c;
    msg_t c_to_s;
} shm_chat_t;

#endif
