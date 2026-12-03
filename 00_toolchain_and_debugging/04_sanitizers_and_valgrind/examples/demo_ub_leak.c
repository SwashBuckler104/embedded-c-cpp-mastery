/*
 * demo_ub_leak.c - a memory leak (not undefined behaviour, but a bug that
 * kills long-running systems). LeakSanitizer, part of ASan on Linux, scans
 * memory at exit for allocations nothing points to:
 *
 *   ERROR: LeakSanitizer: detected memory leaks
 *   Direct leak of 384 byte(s) in 3 object(s) allocated from:
 *       #1 ... in open_log demo_ub_leak.c
 *   SUMMARY: AddressSanitizer: 384 byte(s) leaked in 3 allocation(s).
 *
 * (GCC 11 reports all three; Clang 14 reports two, because one stale copy
 * of a pointer survives in a register: see scrub_stack below.)
 *
 * Valgrind reports the same as "definitely lost". On an MCU, a leak in a
 * path that runs once an hour shows up as a hard fault after a week.
 *
 * Built at -O0 (marker below): at -O2 the compiler may delete an allocation
 * whose result is never used, or merge stack slots, and then there is no bug
 * left at run time for the sanitizer to see. That is legal, and it is why a
 * sanitizer run never proves the absence of a bug in other builds.
 * EMB-EXTRA-FLAGS: -O0
 *
 * EMB-EXPECT(asan-ubsan): LeakSanitizer: detected memory leaks
 *
 * Build and run (with the sanitizer that catches it):
 *   gcc -std=c17 -Wall -Wextra -g -O0 -fsanitize=address,undefined demo_ub_leak.c -o demo_ub_leak && ./demo_ub_leak
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int open_log(const char *name) {
    char *buf = malloc(128);
    if (buf == NULL) {
        return -1;
    }
    strncpy(buf, name, 127);
    buf[127] = '\0';
    if (strlen(buf) > 8) {
        return -2; /* error path: forgot free(buf) */
    }
    free(buf);
    return 0;
}

/* LSan finds leaks by scanning memory and registers for pointers to each
 * block. A copy of the lost pointer left in a register or a dead stack slot
 * hides the leak (a false negative), so overwrite the stack area the helper
 * used before exiting. */
static void scrub_stack(void) {
    volatile char junk[4096];
    for (size_t i = 0; i < sizeof junk; i++) {
        junk[i] = 0;
    }
}

int main(void) {
    for (int i = 0; i < 3; i++) {
        printf("open_log: %d\n", open_log("telemetry_main"));
    }
    scrub_stack();
    return 0;
}
