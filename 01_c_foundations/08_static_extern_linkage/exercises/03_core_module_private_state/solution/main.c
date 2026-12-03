/*
 * Solution 03 - Hide a module's state behind its interface
 *
 * BUILD AND RUN (from this folder: all the .c files together)
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined *.c -o solution && ./solution
 *
 * The fix is one word per definition: static on log_storage, log_length and
 * log_space_left in log.c. static at file scope gives internal linkage, so
 * the names never leave log.c:
 *   nm log.o | grep log_   shows   b log_storage, b log_length, t log_space_left
 * while the public functions stay T (global).
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "log.h"

/* ============ CHECKS ((same as exercise\/main.c)) ============ */

/* Weak references: a weak reference resolves to the real symbol if log.c
 * exports one, and to address 0 (NULL) if log.c keeps the name private. */
extern uint8_t log_storage[] __attribute__((weak));
extern size_t log_length __attribute__((weak));
extern size_t log_space_left(void) __attribute__((weak));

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

static void test_state_is_not_exported(void) {
    const void *volatile storage = log_storage;
    const void *volatile length = &log_length;
    size_t (*volatile space_left)(void) = log_space_left;
    check(storage == NULL, __LINE__);    /* log_storage still exported */
    check(length == NULL, __LINE__);     /* log_length still exported */
    check(space_left == NULL, __LINE__); /* log_space_left still exported */
}

static void test_api_still_works(void) {
    log_init();
    check(log_used() == 0, __LINE__);
    check(log_write("boot"), __LINE__);
    check(log_write("imu ok"), __LINE__);
    check(strcmp(log_contents(), "boot\nimu ok\n") == 0, __LINE__);
    check(log_used() == 12, __LINE__);
}

static void test_full_log_rejects_without_change(void) {
    log_init();
    while (log_write("0123456789")) {
    }
    const size_t used = log_used();
    check(!log_write("x234567890"), __LINE__);
    check(log_used() == used, __LINE__);
    check(used < 64u, __LINE__);
}

int main(void) {
    run("state is not exported", test_state_is_not_exported);
    run("api still works", test_api_still_works);
    run("full log rejects without change", test_full_log_rejects_without_change);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
