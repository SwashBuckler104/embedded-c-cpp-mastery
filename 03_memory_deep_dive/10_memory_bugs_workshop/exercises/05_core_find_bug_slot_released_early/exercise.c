/*
 * Exercise 05 - core (15-20 min) - Find the bug: the command that changes while you read it
 *
 * A command queue between a UART interrupt and the main loop stores messages in a pool of four
 * slots (no heap). Under load, the main loop occasionally executes a command whose bytes are
 * half from one message and half from the next.
 *
 *     #define MQ_SLOTS 4
 *     typedef struct { uint8_t len; uint8_t data[15]; } msg_t;
 *
 *     void mq_init(void);
 *     bool mq_send(const uint8_t *data, uint8_t len); // producer: false if full or len > 15
 *     const msg_t *mq_peek(void);                     // consumer: the oldest message, or NULL;
 *                                                     // valid until mq_release()
 *     void mq_release(void);                          // consumer: done with the oldest message
 *
 * The consumer's pattern is peek, process (during which the interrupt may send more), then
 * release. Find the bug in exercise.c.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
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

/* ===================== YOUR CODE ===================== */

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

/* ============ CHECKS (no need to edit below) ============ */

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

/*
 * HINTS (read one at a time)
 *
 * 1. When does the slot of the message returned by mq_peek go back to the free pool?
 *
 * 2. A pool slot is reused as soon as it's free, just like heap memory. Returning it before the
 *    consumer has finished is a use after free, without any malloc. Free the slot in mq_release.
 *    (Sharing the queue with a real interrupt also needs the index updates to be atomic or done
 *    with interrupts masked: see module 04.)
 */
