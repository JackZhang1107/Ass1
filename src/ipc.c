#include "ipc.h"

struct ipc_ctx {
    int         shmid;
    int         semid;
    shm_chat_t *shm;
};

void lock(ipc_ctx_t *ctx) {
	struct sembuf k;
	k.sem_num = SEM_LOCK;
	k.sem_op = -1;
	k.sem_flg = 0;
	semop(ctx->semid, &k, 1);
}

void unlock(ipc_ctx_t *ctx) {
        struct sembuf k;
        k.sem_num = SEM_LOCK;
        k.sem_op = 1;
        k.sem_flg = 0;
        semop(ctx->semid, &k, 1);
}

ipc_ctx_t *server_init(void) {
	ipc_ctx_t *ctx = (ipc_ctx_t *)calloc(1, sizeof(ipc_ctx_t));
	if (ctx == NULL) {
        	return NULL;
    	}

    	ctx->shmid = shmget(SHM_KEY, sizeof(shm_chat_t), IPC_CREAT | 0644);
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

    	ctx->semid = semget(SEM_KEY, 1, IPC_CREAT | 0644);
    	if (ctx->semid < 0) {
        	perror("semget");
        	shmdt(ctx->shm);
        	shmctl(ctx->shmid, IPC_RMID, NULL);
        	free(ctx);
        	return NULL;
    	}

    	if (semctl(ctx->semid, SEM_LOCK, SETVAL, 1) < 0) {
        	perror("semctl SETVAL");
        	semctl(ctx->semid, SEM_LOCK, IPC_RMID, NULL);
        	shmdt(ctx->shm);
        	shmctl(ctx->shmid, IPC_RMID, NULL);
        	free(ctx);
        	return NULL;
    	}

    	ctx->shm->has_msg = 0;
    	ctx->shm->msg.dir = DIR_SEND;
    	memset(ctx->shm->msg.time, 0, TIME_SIZE);
    	memset(ctx->shm->msg.message, 0, MSG_SIZE);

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

    ctx->semid = semget(SEM_KEY, 1, 0644);
    if (ctx->semid < 0) {
        perror("semget");
        shmdt(ctx->shm);
        free(ctx);
        return NULL;
    }

    return ctx;
}

void transm(ipc_ctx_t *ctx, int dir, const char *message) {

	lock(ctx);
	time_t t = time(NULL);
	struct tm* tm = localtime(&t);
	strftime(ctx->shm->msg.time, TIME_SIZE, "%Y-%m-%d %H:%M:%S", tm);
	strncpy(ctx->shm->msg.message, message, MSG_SIZE - 1);
	ctx->shm->msg.message[MSG_SIZE - 1] = '\0';
	ctx->shm->has_msg = 1;
	ctx->shm->msg.dir = dir;
	unlock(ctx);

}

int receiver(ipc_ctx_t *ctx, msg_t *out) {

	int i = 0;
	lock(ctx);
	if(ctx->shm->has_msg) {
		*out = ctx->shm->msg;
		ctx->shm->has_msg = 0;
		i = 1;
	}

	unlock(ctx);
	return i;
}

void tr_clean(ipc_ctx_t *ctx) {
	shmdt(ctx->shm);
	semctl(ctx->semid, SEM_LOCK, IPC_RMID, NULL);
	shmctl(ctx->shmid, IPC_RMID, NULL);
	free(ctx);
}

void re_clean(ipc_ctx_t *ctx) {
	shmdt(ctx->shm);
	free(ctx);
}
