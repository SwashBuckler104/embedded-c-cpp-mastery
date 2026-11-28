#include <stdint.h>

#include "api.h"
#include "emb_test.h"

/* Weak references: 0 if the module keeps these names private. */
extern uint8_t log_storage[] __attribute__((weak));
extern size_t log_length __attribute__((weak));
extern size_t log_space_left(void) __attribute__((weak));

TEST(state_is_not_exported) {
    const void *volatile storage = log_storage;
    const void *volatile length = &log_length;
    CHECK(storage == NULL);
    CHECK(length == NULL);
    CHECK(log_space_left == NULL);
}

TEST(api_still_works) {
    log_init();
    CHECK_EQ(log_used(), 0);
    CHECK(log_write("boot"));
    CHECK(log_write("imu ok"));
    CHECK_STR(log_contents(), "boot\nimu ok\n");
    CHECK_EQ(log_used(), 12);
}

TEST(full_log_rejects_without_change) {
    log_init();
    while (log_write("0123456789")) {
    }
    const size_t used = log_used();
    CHECK(!log_write("x234567890"));
    CHECK_EQ(log_used(), used);
    CHECK(used < 64u);
}
