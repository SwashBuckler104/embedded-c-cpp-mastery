/*
 * Exercise 03 - core (15 min) - Hide a module's state behind its interface
 *
 * log.c is a working in-RAM log module, but its buffer and counter are
 * ordinary globals with external linkage. Any file can scribble on them, and
 * their names pollute the global symbol namespace: a second module that
 * defines its own log_storage would fail to link.
 *
 * This exercise is several files, because linkage is about how files see
 * each other:
 *   log.h    the module's public interface (don't change it)
 *   log.c    the module: you edit this file
 *   main.c   this file: the checks
 *
 * TASK
 *   Make the module's state and its helper private to log.c, without
 *   changing log.h. Everything in log.h must keep working.
 *
 * HOW THE CHECKS SEE LINKAGE
 *   main.c declares log_storage, log_length and log_space_left as WEAK
 *   references. A weak reference resolves to the real symbol if another file
 *   exports it, and to NULL otherwise. So main.c can tell whether log.c still
 *   exports those names. Weak symbols are a GCC/Clang feature of ELF targets:
 *   vendor startup files use them for interrupt handlers you can override.
 *
 * BUILD AND RUN (from this folder: all the .c files together)
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined *.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with ../solution/.
 *   Stuck? Hints are at the bottom of this file.
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "log.h"

/* ============ CHECKS (no need to edit below) ============ */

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

/*
 * HINTS (read one at a time)
 *
 * 1. One keyword per definition.
 *
 * 2. Helpers that aren't in log.h get the same treatment.
 *
 * 3. Check your work from the command line:
 *      gcc -std=c17 -c log.c && nm log.o | grep log_
 *    Lower-case b, d or t means local (internal linkage); upper-case B, D or T
 *    means global.
 */
