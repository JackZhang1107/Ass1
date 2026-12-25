#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>

#include "ipc.h"
#include "log.h"

#define BUF_SIZE 128

typedef struct {
    ipc_ctx_t *ctx;
    log_t     *lg;
} thread_arg;

static void *recv_loop(void *arg)
{
    thread_arg *ta = (thread_arg *)arg;
    msg_t msg;

    while (1) {
        if (recv(ta->ctx, &msg) == 1) {
            log_append(ta->lg, msg.dir, msg.message);
            printf("\n[RX] %s | %s\n", msg.time, msg.message);
            printf("> ");
            fflush(stdout);
        }
    }

    return NULL;
}

static int send_message(ipc_ctx_t *ctx, log_t *lg, const char *text)
{
    msg_t msg;

    if (text == NULL || strlen(text) == 0) {
        return 0;
    }

    memset(&msg, 0, sizeof(msg));
    msg.dir = DIR_SEND;
    strncpy(msg.message, text, sizeof(msg.message) - 1);
    msg.message[sizeof(msg.message) - 1] = '\0';

    transm(ctx, &msg);
    log_append(lg, msg.dir, msg.message);
    printf("[TX] %s\n", msg.message);
    return 1;
}

int main(void)
{
    ipc_ctx_t *ctx;
    log_t     *lg;
    char       line[BUF_SIZE];
    char       cmd[8];
    int        from, to;

    ctx = server_init();
    if (ctx == NULL) {
        return 1;
    }

    lg = log_create("server_log.txt");
    if (lg == NULL) {
        tr_clean(ctx);
        return 1;
    }

    log_reload(lg);

    thread_arg ta = {ctx, lg};
    pthread_t  recv_tid;
    pthread_create(&recv_tid, NULL, recv_loop, &ta);
    pthread_detach(recv_tid);

    printf("Server ready. 输入 s 消息发送，p 查看日志，d 删除日志，q 退出。\n");

    while (1) {
        printf("> ");
        if (fgets(line, sizeof(line), stdin) == NULL) {
            break;
        }

        line[strcspn(line, "\n")] = '\0';

        if (strcmp(line, "q") == 0) {
            break;
        }

        if (strcmp(line, "p") == 0) {
            log_show(lg, 1, 10000);
            continue;
        }

        if (sscanf(line, "%7s %d %d", cmd, &from, &to) == 3) {
            if (strcmp(cmd, "p") == 0) {
                log_show(lg, from, to);
            } else if (strcmp(cmd, "d") == 0) {
                log_delete_range(lg, from, to);
            } else {
                printf("无效命令。\n");
            }
            continue;
        }

        if (sscanf(line, "%7s", cmd) == 1) {
            if (strcmp(cmd, "d") == 0) {
                printf("请输入删除区间：d n m。\n");
                continue;
            }
        }

        if (strncmp(line, "s ", 2) == 0) {
            send_message(ctx, lg, line + 2);
        } else if (strcmp(line, "s") == 0) {
            printf("请输入要发送的消息。\n");
        } else {
            printf("无效命令。\n");
        }
    }

    log_destroy(lg);
    tr_clean(ctx);
    return 0;
}
