#include <stdint.h>
#include <string.h>

#include "api.h"
#include "emb_test.h"

static bool send_str(const char *s) { return mq_send((const uint8_t *)s, (uint8_t)strlen(s)); }

static int msg_is(const msg_t *m, const char *s) {
    return m != NULL && m->len == strlen(s) && memcmp(m->data, s, m->len) == 0;
}

TEST(fifo_order) {
    mq_init();
    REQUIRE(send_str("MOVE 10"));
    REQUIRE(send_str("STOP"));
    CHECK(msg_is(mq_peek(), "MOVE 10"));
    CHECK(msg_is(mq_peek(), "MOVE 10")); /* peeking again: still the oldest */
    mq_release();
    CHECK(msg_is(mq_peek(), "STOP"));
    mq_release();
    CHECK(mq_peek() == NULL);
}

TEST(message_stays_intact_while_the_producer_keeps_sending) {
    mq_init();
    REQUIRE(send_str("SET SPEED 1500"));
    const msg_t *cmd = mq_peek();
    REQUIRE(cmd != NULL);
    /* while the main loop works on cmd, the interrupt queues more */
    CHECK(send_str("LED ON"));
    CHECK(send_str("LED OFF"));
    CHECK(send_str("PING"));
    CHECK(!send_str("ONE TOO MANY")); /* 4 slots: 1 held by the consumer + 3 queued */
    CHECK(msg_is(cmd, "SET SPEED 1500"));
    mq_release();
    CHECK(msg_is(mq_peek(), "LED ON"));
    CHECK(send_str("PONG")); /* the released slot is reusable now */
}
