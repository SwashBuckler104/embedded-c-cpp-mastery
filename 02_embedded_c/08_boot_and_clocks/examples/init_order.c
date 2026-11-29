/*
 * What runs before main. On a hosted system the C runtime does it; on bare
 * metal the reset handler does the same steps itself:
 *
 *   1. .data copied from flash, .bss zeroed  (see 03_memory_deep_dive/01)
 *   2. SystemInit: FPU enable, clocks, flash wait states
 *   3. constructors from .init_array, lowest priority number first, then the
 *      ones without a priority     (newlib: __libc_init_array)
 *   4. main
 *
 * GCC and Clang support __attribute__((constructor(N))) in C. Priorities up
 * to 100 are reserved for the implementation.
 */
#include <stdint.h>
#include <string.h>

#include "emb_test.h"

static uint32_t g_initialised = 7u; /* step 1: valid before any constructor */
static char g_log[32];
static size_t g_len;

static void log_char(char c) {
    if (g_len + 1u < sizeof g_log) {
        g_log[g_len++] = c;
    }
}

__attribute__((constructor(101))) static void ctor_early(void) {
    log_char(g_initialised == 7u ? 'd' : '?'); /* .data is already in place */
    log_char('1');
}

__attribute__((constructor(200))) static void ctor_late(void) { log_char('2'); }

__attribute__((constructor)) static void ctor_default(void) { log_char('3'); }

TEST(constructors_ran_in_priority_order_before_main) {
    log_char('m');
    CHECK_STR(g_log, "d123m");
}
