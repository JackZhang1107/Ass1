#include "log.h"

typedef struct node {
    char         time[TIME_SIZE];
    int          dir;
    char         message[MSG_SIZE];
    struct node *next;
} node;

struct log {
    node           *head;
    int             count;
    char            filename[64];
    pthread_mutex_t mutex;
};

static node *create_node(int dir, const char *message)
{
    node *n = (node *)malloc(sizeof(node));
    if (n == NULL) return NULL;

    time_t t = time(NULL);
    struct tm *tm = localtime(&t);
    strftime(n->time, TIME_SIZE, "%Y-%m-%d %H:%M:%S", tm);
    n->dir = dir;
    strncpy(n->message, message, MSG_SIZE - 1);
    n->message[MSG_SIZE - 1] = '\0';
    n->next = NULL;

    return n;
}

static void add_node(node **head, node *new_node)
{
    if (*head == NULL) {
        *head = new_node;
        return;
    }

    node *curr = *head;
    while (curr->next != NULL) {
        curr = curr->next;
    }
    curr->next = new_node;
}

static void delete_node(node **head, int from, int to)
{
    node *prev = NULL;
    node *curr = *head;
    int i = 1;

    while (curr != NULL && i <= to) {
        if (i >= from) {
            node *dead = curr;
            if (prev == NULL) {
                *head = curr->next;
            } else {
                prev->next = curr->next;
            }
            curr = curr->next;
            free(dead);
        } else {
            prev = curr;
            curr = curr->next;
        }
        i++;
    }
}

static void list_print(node **head, int from, int to)
{
    if (head == NULL || *head == NULL) {
        printf("(日志为空)\n");
        return;
    }

    node *curr = *head;
    int i = 1;
    while (curr != NULL) {
        if (i >= from && i <= to) {
            printf("[%d] %s [%d] %s\n", i, curr->time, curr->dir, curr->message);
        }
        curr = curr->next;
        i++;
    }
}

static void delall(node **head)
{
    node *curr = *head;
    while (curr != NULL) {
        node *next = curr->next;
        free(curr);
        curr = next;
    }
    *head = NULL;
}

log_t *log_create(const char *filename)
{
    log_t *lg = (log_t *)calloc(1, sizeof(log_t));
    if (lg == NULL) return NULL;

    pthread_mutex_init(&lg->mutex, NULL);

    strncpy(lg->filename, filename, sizeof(lg->filename) - 1);
    lg->filename[sizeof(lg->filename) - 1] = '\0';
    log_reload(lg);
    return lg;
}

void log_reload(log_t *lg)
{
    if (lg == NULL) return;

    delall(&lg->head);
    lg->count = 0;

    FILE *fp = fopen(lg->filename, "r");
    if (fp == NULL) return;

    char line[TIME_SIZE + 2 + MSG_SIZE + 4];
    while (fgets(line, sizeof(line), fp) != NULL) {
        node *n = (node *)malloc(sizeof(node));
        if (n == NULL) break;

        char *p1 = strchr(line, '|');
        if (p1 == NULL) { free(n); continue; }
        *p1 = '\0';
        strncpy(n->time, line, TIME_SIZE - 1);
        n->time[TIME_SIZE - 1] = '\0';

        char *p2 = strchr(p1 + 1, '|');
        if (p2 == NULL) { free(n); continue; }
        n->dir = atoi(p1 + 1);
        *p2 = '\0';
        strncpy(n->message, p2 + 1, MSG_SIZE - 1);
        n->message[MSG_SIZE - 1] = '\0';
        n->next = NULL;

        add_node(&lg->head, n);
        lg->count++;
    }

    fclose(fp);
}

void log_append(log_t *lg, int dir, const char *message)
{
    if (lg == NULL) return;

    pthread_mutex_lock(&lg->mutex);

    node *n = create_node(dir, message);
    if (n == NULL) {
        pthread_mutex_unlock(&lg->mutex);
        return;
    }

    FILE *fp = fopen(lg->filename, "a");
    if (fp != NULL) {
        fprintf(fp, "%s|%d|%s\n", n->time, n->dir, n->message);
        fclose(fp);
    }

    add_node(&lg->head, n);
    lg->count++;

    pthread_mutex_unlock(&lg->mutex);
}

void log_show(log_t *lg, int from, int to)
{
    if (lg == NULL) return;

    pthread_mutex_lock(&lg->mutex);
    list_print(&lg->head, from, to);
    pthread_mutex_unlock(&lg->mutex);
}

int log_delete_range(log_t *lg, int from, int to)
{
    if (lg == NULL) return 0;

    pthread_mutex_lock(&lg->mutex);

    if (from < 1) from = 1;
    if (to > lg->count) to = lg->count;
    if (from > to) {
        pthread_mutex_unlock(&lg->mutex);
        return 0;
    }

    int removed = to - from + 1;
    delete_node(&lg->head, from, to);
    lg->count -= removed;

    FILE *fp = fopen(lg->filename, "w");
    if (fp != NULL) {
        node *p = lg->head;
        while (p != NULL) {
            fprintf(fp, "%s|%d|%s\n", p->time, p->dir, p->message);
            p = p->next;
        }
        fclose(fp);
    }

    pthread_mutex_unlock(&lg->mutex);
    return removed;
}

void log_destroy(log_t *lg)
{
    if (lg == NULL) return;

    delall(&lg->head);
    pthread_mutex_destroy(&lg->mutex);
    free(lg);
}
