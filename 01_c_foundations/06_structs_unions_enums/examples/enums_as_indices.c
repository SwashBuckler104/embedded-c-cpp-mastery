/*
 * enums_as_indices.c - enums as table indices, kept in sync by the compiler
 *
 * An enum is a set of named int constants. End it with a COUNT value, size
 * lookup tables with it, and add a _Static_assert so the build fails if
 * someone adds an enum value but forgets the table entry.
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g enums_as_indices.c -o enums_as_indices && ./enums_as_indices
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

typedef enum {
    LED_OFF,
    LED_SLOW_BLINK,
    LED_FAST_BLINK,
    LED_ON,
    LED_PATTERN_COUNT /* always last: the number of real values */
} led_pattern_t;

/* Designated initialisers: each entry is tied to its enum name, not its position. */
static const unsigned kPeriodMs[] = {
    [LED_OFF] = 0,
    [LED_SLOW_BLINK] = 1000,
    [LED_FAST_BLINK] = 200,
    [LED_ON] = 0,
};
_Static_assert(sizeof kPeriodMs / sizeof kPeriodMs[0] == LED_PATTERN_COUNT,
               "kPeriodMs must have one entry per led_pattern_t");

static unsigned period_of(led_pattern_t p) {
    /* An enum variable can hold values outside its list (for example after a
     * cast from wire data), so check the range before indexing. */
    if ((unsigned)p >= LED_PATTERN_COUNT) {
        return 0;
    }
    return kPeriodMs[p];
}

typedef enum { BIT_TX = 1u << 0, BIT_RX = 1u << 1, BIT_ERR = 1u << 2 } uart_event_bits_t;

int main(void) {
    printf("--- 1. Table lookup with a range check ---\n");
    printf("period_of(LED_SLOW_BLINK)    = %u ms\n", period_of(LED_SLOW_BLINK));
    printf("period_of(LED_FAST_BLINK)    = %u ms\n", period_of(LED_FAST_BLINK));
    printf("period_of((led_pattern_t)42) = %u ms   (out of range: safe default)\n",
           period_of((led_pattern_t)42));

    printf("\n--- 2. Enum constants are ints ---\n");
    /* In C the constants have type int. The enum type itself is an integer type
     * the compiler picks: int on GCC and Clang, unless you build with
     * -fshort-enums (common in Arm embedded toolchains), where it can be 1 byte. */
    printf("sizeof(LED_ON) = %zu, sizeof(led_pattern_t) = %zu\n", sizeof(LED_ON),
           sizeof(led_pattern_t));

    printf("\n--- 3. Enums for bit flags ---\n");
    unsigned events = BIT_TX | BIT_ERR; /* combine in an unsigned, not in the enum type */
    printf("events = 0x%X: ERR is %s, RX is %s\n", events, events & BIT_ERR ? "set" : "clear",
           events & BIT_RX ? "set" : "clear");
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. Table lookup with a range check ---
 *   period_of(LED_SLOW_BLINK)    = 1000 ms
 *   period_of(LED_FAST_BLINK)    = 200 ms
 *   period_of((led_pattern_t)42) = 0 ms   (out of range: safe default)
 *
 *   --- 2. Enum constants are ints ---
 *   sizeof(LED_ON) = 4, sizeof(led_pattern_t) = 4
 *
 *   --- 3. Enums for bit flags ---
 *   events = 0x5: ERR is set, RX is clear
 */
