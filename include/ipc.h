#ifndef IPC_H
#define IPC_H

#include "common.h"

typedef struct ipc_ctx ipc_ctx_t;

void lock(ipc_ctx_t *ctx);
void unlock(ipc_ctx_t *ctx);

ipc_ctx_t *server_init(void);
ipc_ctx_t *client_init(void);

void transm(ipc_ctx_t *ctx, int dir, const char *message);
int  receiver(ipc_ctx_t *ctx, msg_t *out);

void tr_clean(ipc_ctx_t *ctx);
void re_clean(ipc_ctx_t *ctx);

#endif
