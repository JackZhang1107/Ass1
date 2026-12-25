#ifndef IPC_H
#define IPC_H

#include "common.h"

typedef struct ipc_ctx ipc_ctx_t;

int  lock(ipc_ctx_t *ctx, unsigned short sem_num);
int  unlock(ipc_ctx_t *ctx, unsigned short sem_num);

ipc_ctx_t *server_init(void);
ipc_ctx_t *client_init(void);

int  transm(ipc_ctx_t *ctx, const msg_t *msg);
int  recv(ipc_ctx_t *ctx, msg_t *out);

void tr_clean(ipc_ctx_t *ctx);
void re_clean(ipc_ctx_t *ctx);

#endif
