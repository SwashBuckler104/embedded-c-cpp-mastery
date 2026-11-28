/*
 * enums_as_indices.c - an enum is a set of named int constants. Pair it with
 * a COUNT sentinel, size lookup tables with it, and let the compiler check
 * that the table and the enum stay in sync.
 */
#include <stddef.h>

#include "emb_test.h"

typedef enum {
    LED_OFF,
    LED_SLOW_BLINK,
    LED_FAST_BLINK,
    LED_ON,
    LED_PATTERN_COUNT /* always last: number of real values */
} led_pattern_t;

static const unsigned kPeriodMs[] = {
    [LED_OFF] = 0, [LED_SLOW_BLINK] = 1000, [LED_FAST_BLINK] = 200, [LED_ON] = 0,
};
_Static_assert(sizeof kPeriodMs / sizeof kPeriodMs[0] == LED_PATTERN_COUNT,
               "kPeriodMs must have one entry per led_pattern_t");

static unsigned period_of(led_pattern_t p) {
    /* An enum variable can hold values outside its list (e.g. from a cast of
     * wire data), so range-check before indexing. */
    if ((unsigned)p >= LED_PATTERN_COUNT) {
        return 0;
    }
    return kPeriodMs[p];
}

TEST(lookup_with_range_check) {
    CHECK_EQ(period_of(LED_SLOW_BLINK), 1000);
    CHECK_EQ(period_of(LED_FAST_BLINK), 200);
    CHECK_EQ(period_of((led_pattern_t)42), 0);
}

TEST(enum_constants_are_int) {
    /* In C the constants have type int; the enum type itself is some integer
     * type chosen by the compiler (int on GCC/Clang unless values need more,
     * or with -fshort-enums, common on ARM embedded toolchains, as small as 1 byte). */
    CHECK_EQ(sizeof(LED_ON), sizeof(int));
    CHECK(sizeof(led_pattern_t) <= sizeof(int));
}

typedef enum { BIT_TX = 1u << 0, BIT_RX = 1u << 1, BIT_ERR = 1u << 2 } uart_event_bits_t;

TEST(enums_for_flag_values) {
    unsigned events = BIT_TX | BIT_ERR; /* combine as unsigned, not as the enum type */
    CHECK(events & BIT_ERR);
    CHECK(!(events & BIT_RX));
}
