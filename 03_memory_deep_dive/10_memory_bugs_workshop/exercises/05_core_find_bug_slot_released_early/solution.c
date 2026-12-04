/*
 * Solution 05 - Find the bug: the command that changes while you read it
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define MQ_SLOTS 4u
#define MQ_MAX 15u

typedef struct {
    uint8_t len;
    uint8_t data[MQ_MAX];
} msg_t;

/* ===================== SOLUTION ===================== */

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

/* ============ CHECKS (same as exercise.c) ============ */

static int failures = 0;

static int check(int ok, int line) {
    if (!ok) {
        printf("      line %d: check failed\n", line);
        failures++;
    }
    return ok;
}

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

static bool send_str(const char *s) { return mq_send((const uint8_t *)s, (uint8_t)strlen(s)); }

static int msg_is(const msg_t *m, const char *s) {
    return m != NULL && m->len == strlen(s) && memcmp(m->data, s, m->len) == 0;
}

static void test_fifo_order(void) {
    mq_init();
    if (!check(send_str("MOVE 10"), __LINE__)) return;
    if (!check(send_str("STOP"), __LINE__)) return;
    check(msg_is(mq_peek(), "MOVE 10"), __LINE__);
    check(msg_is(mq_peek(), "MOVE 10"), __LINE__); /* peeking again: still the oldest */
    mq_release();
    check(msg_is(mq_peek(), "STOP"), __LINE__);
    mq_release();
    check(mq_peek() == NULL, __LINE__);
}

static void test_message_stays_intact_while_the_producer_keeps_sending(void) {
    mq_init();
    if (!check(send_str("SET SPEED 1500"), __LINE__)) return;
    const msg_t *cmd = mq_peek();
    if (!check(cmd != NULL, __LINE__)) return;
    /* while the main loop works on cmd, the interrupt queues more */
    check(send_str("LED ON"), __LINE__);
    check(send_str("LED OFF"), __LINE__);
    check(send_str("PING"), __LINE__);
    check(!send_str("ONE TOO MANY"), __LINE__); /* 4 slots: 1 held by the consumer + 3 queued */
    check(msg_is(cmd, "SET SPEED 1500"), __LINE__);
    mq_release();
    check(msg_is(mq_peek(), "LED ON"), __LINE__);
    check(send_str("PONG"), __LINE__); /* the released slot is reusable now */
}

int main(void) {
    run("fifo order", test_fifo_order);
    run("message stays intact while the producer keeps sending",
        test_message_stays_intact_while_the_producer_keeps_sending);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
