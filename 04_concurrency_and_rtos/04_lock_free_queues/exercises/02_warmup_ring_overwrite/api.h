#ifndef HISTORY_API_H
#define HISTORY_API_H
#include <stddef.h>
#include <stdint.h>
#define HIST_CAP 8u
typedef struct {
    int32_t buf[HIST_CAP];
    uint32_t head;
    uint32_t count;
} history_t;
void hist_init(history_t *h);
void hist_push(history_t *h, int32_t v);
size_t hist_count(const history_t *h);
size_t hist_snapshot(const history_t *h, int32_t *out);
#endif
