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
    const unsigned i = s_fifo[s_head];
    s_head = (s_head + 1u) % MQ_SLOTS; /* take it off the queue... */
    s_count--;
    s_in_use[i] = false; /* ...and give the slot back */
    return &s_slot[i];
}

void mq_release(void) {
    /* nothing left to do: mq_peek already freed the slot */
}
