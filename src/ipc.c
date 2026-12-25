#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include "ipc.h"
#include <errno.h>

#ifdef _SEM_SEMUN_UNDEFINED
union semun {
    int val;
    struct semid_ds *buf;
    unsigned short *array;
    struct seminfo *__buf;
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

// 等待空位或新消息，最多等500毫秒
static int lock(ipc_ctx_t *ctx, unsigned short num) {
	struct sembuf k;
	struct timespec timeout = {0, 500000000L};

	k.sem_num = num;
	k.sem_op = -1;
	k.sem_flg = 0;

	if (semtimedop(ctx->semid, &k, 1, &timeout) < 0) {
		if (errno == EAGAIN) {
			return 0;
		}
		return -1;
	}
	return 1;
}

static int unlock(ipc_ctx_t *ctx, unsigned short num) {
	struct sembuf k;
	k.sem_num = num;
	k.sem_op = 1;
	k.sem_flg = 0;

	while (semop(ctx->semid, &k, 1) < 0) {
		if (errno != EINTR) {
			return -1;
		}
	}
	return 1;
}

ipc_ctx_t *server_init(void) {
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

	ctx->tx.buf = &ctx->shm->s_to_c;
	ctx->tx.empty = SEM_S2C_EMPTY;
	ctx->tx.full = SEM_S2C_FULL;

	ctx->rx.buf = &ctx->shm->c_to_s;
	ctx->rx.empty = SEM_C2S_EMPTY;
	ctx->rx.full = SEM_C2S_FULL;
	return ctx;
}

ipc_ctx_t *client_init(void) {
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

	ctx->tx.buf = &ctx->shm->c_to_s;
	ctx->tx.empty = SEM_C2S_EMPTY;
	ctx->tx.full = SEM_C2S_FULL;

	ctx->rx.buf = &ctx->shm->s_to_c;
	ctx->rx.empty = SEM_S2C_EMPTY;
	ctx->rx.full = SEM_S2C_FULL;
	return ctx;
}

int transm(ipc_ctx_t *ctx, const msg_t *msg) {
	int i;
	time_t t;
	struct tm tm;

	if (ctx == NULL || msg == NULL) {
		errno = EINVAL;
		return -1;
	}

	i = lock(ctx, ctx->tx.empty);
	if (i != 1) {
		return i;
	}

	t = time(NULL);
	if (t == (time_t)-1 || localtime_r(&t, &tm) == NULL) {
		int err = errno;
		if (unlock(ctx, ctx->tx.empty) == 1) {
			errno = err;
		}
		return -1;
	}

	strftime(ctx->tx.buf->time, TIME_SIZE, "%Y-%m-%d %H:%M:%S", &tm);
	ctx->tx.buf->dir = DIR_SEND;
	strncpy(ctx->tx.buf->message, msg->message, MSG_SIZE - 1);
	ctx->tx.buf->message[MSG_SIZE - 1] = '\0';

	return unlock(ctx, ctx->tx.full);
}

int recv(ipc_ctx_t *ctx, msg_t *out) {
	int i;

	if (ctx == NULL || out == NULL) {
		errno = EINVAL;
		return -1;
	}

	i = lock(ctx, ctx->rx.full);
	if (i != 1) {
		return i;
	}

	*out = *ctx->rx.buf;
	out->dir = DIR_RECV;

	return unlock(ctx, ctx->rx.empty);
}

void tr_clean(ipc_ctx_t *ctx) {
	shmdt(ctx->shm);
	semctl(ctx->semid, 0, IPC_RMID, NULL);
	shmctl(ctx->shmid, IPC_RMID, NULL);
	free(ctx);
}

void re_clean(ipc_ctx_t *ctx) {
	shmdt(ctx->shm);
	free(ctx);
}
