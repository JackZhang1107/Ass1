#include "ipc.h"
#include <errno.h>

#ifdef _SEM_SEMUN_UNDEFINED
union semun {
    int              val;
    struct semid_ds *buf;
    unsigned short  *array;
};
#endif

typedef struct {
    msg_t          *buf;
    unsigned short  empty;
    unsigned short  full;
} channel_t;

struct ipc_ctx {
    int         shmid;
    int         semid;
    shm_chat_t *shm;
    channel_t   tx;
    channel_t   rx;
};

int lock(ipc_ctx_t *ctx, unsigned short sem_num)
{
    struct sembuf op;

    op.sem_num = sem_num;
    op.sem_op  = -1;
    op.sem_flg = 0;

    if (semop(ctx->semid, &op, 1) < 0) {
        if (errno != EINTR) {
            return -1;
        }
    }

    return 1;
}

int unlock(ipc_ctx_t *ctx, unsigned short sem_num)
{
    struct sembuf op;

    op.sem_num = sem_num;
    op.sem_op  = 1;
    op.sem_flg = 0;

    while (semop(ctx->semid, &op, 1) < 0) {
        if (errno != EINTR) {
            return -1;
        }
    }

    return 1;
}

ipc_ctx_t *server_init(void)
{
    ipc_ctx_t *ctx = (ipc_ctx_t *)calloc(1, sizeof(ipc_ctx_t));
    if (ctx == NULL) {
        return NULL;
    }

    ctx->shmid = shmget(SHM_KEY, sizeof(shm_chat_t), IPC_CREAT | IPC_EXCL | 0644);
    if (ctx->shmid < 0) {
        perror("shmget");
        free(ctx);
        return NULL;
    }

    ctx->shm = (shm_chat_t *)shmat(ctx->shmid, NULL, 0);
    if (ctx->shm == (shm_chat_t *)-1) {
        perror("shmat");
        shmctl(ctx->shmid, IPC_RMID, NULL);
        free(ctx);
        return NULL;
    }

    ctx->semid = semget(SEM_KEY, SEM_COUNT, IPC_CREAT | IPC_EXCL | 0644);
    if (ctx->semid < 0) {
        perror("semget");
        shmdt(ctx->shm);
        shmctl(ctx->shmid, IPC_RMID, NULL);
        free(ctx);
        return NULL;
    }

    unsigned short values[SEM_COUNT] = {1, 0, 1, 0};
    union semun arg;
    arg.array = values;

    if (semctl(ctx->semid, 0, SETALL, arg) < 0) {
        perror("semctl SETALL");
        semctl(ctx->semid, 0, IPC_RMID, NULL);
        shmdt(ctx->shm);
        shmctl(ctx->shmid, IPC_RMID, NULL);
        free(ctx);
        return NULL;
    }

    memset(ctx->shm, 0, sizeof(shm_chat_t));

    ctx->tx.buf   = &ctx->shm->s_to_c;
    ctx->tx.empty = SEM_S2C_EMPTY;
    ctx->tx.full  = SEM_S2C_FULL;

    ctx->rx.buf   = &ctx->shm->c_to_s;
    ctx->rx.empty = SEM_C2S_EMPTY;
    ctx->rx.full  = SEM_C2S_FULL;

    return ctx;
}

ipc_ctx_t *client_init(void)
{
    ipc_ctx_t *ctx = (ipc_ctx_t *)calloc(1, sizeof(ipc_ctx_t));
    if (ctx == NULL) {
        return NULL;
    }

    ctx->shmid = shmget(SHM_KEY, sizeof(shm_chat_t), 0644);
    if (ctx->shmid < 0) {
        perror("shmget");
        free(ctx);
        return NULL;
    }

    ctx->shm = (shm_chat_t *)shmat(ctx->shmid, NULL, 0);
    if (ctx->shm == (shm_chat_t *)-1) {
        perror("shmat");
        free(ctx);
        return NULL;
    }

    ctx->semid = semget(SEM_KEY, SEM_COUNT, 0644);
    if (ctx->semid < 0) {
        perror("semget");
        shmdt(ctx->shm);
        free(ctx);
        return NULL;
    }

    ctx->tx.buf   = &ctx->shm->c_to_s;
    ctx->tx.empty = SEM_C2S_EMPTY;
    ctx->tx.full  = SEM_C2S_FULL;

    ctx->rx.buf   = &ctx->shm->s_to_c;
    ctx->rx.empty = SEM_S2C_EMPTY;
    ctx->rx.full  = SEM_S2C_FULL;

    return ctx;
}

int transm(ipc_ctx_t *ctx, const msg_t *msg)
{
    msg_t *target;

    if (ctx == NULL || msg == NULL) {
        errno = EINVAL;
        return -1;
    }

    target = ctx->tx.buf;

    if (lock(ctx, ctx->tx.empty) != 1) {
        return -1;
    }

    time_t t = time(NULL);
    struct tm tm;
    localtime_r(&t, &tm);

    strftime(target->time, TIME_SIZE, "%Y-%m-%d %H:%M:%S", &tm);
    target->dir = DIR_SEND;
    strncpy(target->message, msg->message, MSG_SIZE - 1);
    target->message[MSG_SIZE - 1] = '\0';

    return unlock(ctx, ctx->tx.full);
}

int recv(ipc_ctx_t *ctx, msg_t *out)
{
    if (ctx == NULL || out == NULL) {
        errno = EINVAL;
        return -1;
    }

    if (lock(ctx, ctx->rx.full) != 1) {
        return -1;
    }

    *out = *ctx->rx.buf;
    out->dir = DIR_RECV;

    return unlock(ctx, ctx->rx.empty);
}

void tr_clean(ipc_ctx_t *ctx)
{
    if (ctx == NULL) {
        return;
    }

    shmdt(ctx->shm);
    semctl(ctx->semid, 0, IPC_RMID, NULL);
    shmctl(ctx->shmid, IPC_RMID, NULL);
    free(ctx);
}

void re_clean(ipc_ctx_t *ctx)
{
    if (ctx == NULL) {
        return;
    }

    shmdt(ctx->shm);
    free(ctx);
}
