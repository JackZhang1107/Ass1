#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ipc.h"
#include "log.h"

#define BUF_SIZE 128

int main(void) {
    ipc_ctx_t *ctx;
    log_t *lg;
    msg_t msg;
    char buf[BUF_SIZE];
    int choice;
    int from, to;

    ctx = server_init();
    if (ctx == NULL) {
        return 1;
    }

    lg = log_create("assignment1.log");
    if (lg == NULL) {
        tr_clean(ctx);
        return 1;
    }

    log_reload(lg);

    while (1) {
        if (receiver(ctx, &msg) == 1) {
            log_append(lg, msg.time, msg.dir, msg.message);
            printf("\n[收到] %s | %s\n", msg.time, msg.message);
        }

        printf("\n========= Server =========\n");
        printf("1. 发送消息\n");
        printf("2. 查看全部日志\n");
        printf("3. 查看区间日志\n");
        printf("4. 删除区间日志\n");
        printf("5. 退出\n");
        printf("请选择: ");

        if (scanf("%d", &choice) != 1) {
            getchar();
            printf("输入无效。\n");
            continue;
        }
        getchar();

        switch (choice) {
            case 1:
                printf("输入消息: ");
                fgets(buf, sizeof(buf), stdin);
                buf[strcspn(buf, "\n")] = '\0';

                if (strlen(buf) == 0) {
                    printf("消息为空，未发送。\n");
                    break;
                }

                memset(&msg, 0, sizeof(msg));
                msg.dir = DIR_SELF;
                strncpy(msg.message, buf, sizeof(msg.message) - 1);
                msg.message[sizeof(msg.message) - 1] = '\0';

                transm(ctx, &msg);
                log_append(lg, msg.time, msg.dir, msg.message);
                break;

            case 2:
                log_show(lg, 1, lg->count);
                break;

            case 3:
                printf("起始序号: ");
                scanf("%d", &from);
                printf("结束序号: ");
                scanf("%d", &to);
                getchar();
                log_show(lg, from, to);
                break;

            case 4:
                printf("起始序号: ");
                scanf("%d", &from);
                printf("结束序号: ");
                scanf("%d", &to);
                getchar();
                log_delete_range(lg, from, to);
                break;

            case 5:
                goto exit;

            default:
                printf("选项无效。\n");
                break;
        }
    }

exit:
    log_destroy(lg);
    tr_clean(ctx);
    return 0;
}
