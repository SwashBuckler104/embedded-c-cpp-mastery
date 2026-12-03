/*
 * init_order.c - what runs before main, and in which order
 *
 * On Linux the C runtime does it; on bare metal the reset handler does the
 * same steps itself:
 *
 *   1. .data copied from flash, .bss zeroed  (see 03_memory_deep_dive/01)
 *   2. SystemInit: FPU enable, clocks, flash wait states
 *   3. constructors from .init_array, lowest priority number first, then the
 *      ones without a priority     (newlib: __libc_init_array)
 *   4. main
 *
 * GCC and Clang support __attribute__((constructor(N))) in C. Priorities up
 * to 100 are reserved for the implementation.
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g init_order.c -o init_order && ./init_order
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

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

int main(void) {
    log_char('m');
    printf("order of events: \"%s\"\n", g_log);
    printf("  d1  constructor 101 ran first, and .data (g_initialised = 7) was already set\n");
    printf("  2   constructor 200\n");
    printf("  3   the constructor without a priority\n");
    printf("  m   main\n");
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   order of events: "d123m"
 *     d1  constructor 101 ran first, and .data (g_initialised = 7) was already set
 *     2   constructor 200
 *     3   the constructor without a priority
 *     m   main
 */
