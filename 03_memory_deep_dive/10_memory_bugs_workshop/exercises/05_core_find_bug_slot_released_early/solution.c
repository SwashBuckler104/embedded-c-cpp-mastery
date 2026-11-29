#include <stddef.h>
#include <string.h>

#include "api.h"

static msg_t s_slot[MQ_SLOTS];
static bool s_in_use[MQ_SLOTS];
static uint8_t s_fifo[MQ_SLOTS]; /* slot indices, oldest first */
static unsigned s_head, s_count;

void mq_init(void) {
    memset(s_in_use, 0, sizeof s_in_use);
    s_head = s_count = 0;
}

bool mq_send(const uint8_t *data, uint8_t len) {
    if (len > MQ_MAX || s_count == MQ_SLOTS) {
        return false;
    }
    unsigned i = 0;
    while (i < MQ_SLOTS && s_in_use[i]) {
        i++;
    }
    if (i == MQ_SLOTS) {
        return false;
    }
    s_in_use[i] = true;
    s_slot[i].len = len;
    memcpy(s_slot[i].data, data, len);
    s_fifo[(s_head + s_count) % MQ_SLOTS] = (uint8_t)i;
    s_count++;
    return true;
}

const msg_t *mq_peek(void) {
    if (s_count == 0u) {
        return NULL;
    }
    return &s_slot[s_fifo[s_head]]; /* still owned by the queue until mq_release */
}

void mq_release(void) {
    if (s_count == 0u) {
        return;
    }
    s_in_use[s_fifo[s_head]] = false; /* the consumer is done: now the slot may be reused */
    s_head = (s_head + 1u) % MQ_SLOTS;
    s_count--;
}
