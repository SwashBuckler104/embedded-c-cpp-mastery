#ifndef SLOT_EARLY_API_H
#define SLOT_EARLY_API_H
#include <stdbool.h>
#include <stdint.h>

#define MQ_SLOTS 4u
#define MQ_MAX 15u

typedef struct {
    uint8_t len;
    uint8_t data[MQ_MAX];
} msg_t;

void mq_init(void);
bool mq_send(const uint8_t *data, uint8_t len);
const msg_t *mq_peek(void);
void mq_release(void);
#endif
