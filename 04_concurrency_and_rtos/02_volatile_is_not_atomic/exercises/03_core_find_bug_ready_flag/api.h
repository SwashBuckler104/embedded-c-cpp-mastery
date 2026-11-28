#ifndef READY_FLAG_API_H
#define READY_FLAG_API_H
#include <stdbool.h>
#include <stdint.h>
typedef struct {
    int32_t x, y, z;
    uint32_t seq;
} sample_t;
void mailbox_publish(const sample_t *s);
bool mailbox_take(sample_t *out);
#endif
