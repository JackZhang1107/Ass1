#ifndef LOG_H
#define LOG_H

#include "common.h"
#include <pthread.h>

typedef struct log log_t;

log_t *log_create(const char *filename);
void   log_destroy(log_t *lg);

void   log_append(log_t *lg, int dir, const char *message);
void   log_show(log_t *lg, int from, int to);
int    log_delete_range(log_t *lg, int from, int to);
void   log_reload(log_t *lg);

#endif
