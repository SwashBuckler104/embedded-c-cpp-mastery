/*
 * Solution 02 - An overwriting history buffer
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread solution.c -o solution && ./solution
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define HIST_CAP 8u
typedef struct {
    int32_t buf[HIST_CAP];
    uint32_t head;
    uint32_t count;
} history_t;

/* ===================== SOLUTION ===================== */

void hist_init(history_t *h) {
    h->head = 0;
    h->count = 0;
}

void hist_push(history_t *h, int32_t v) {
    h->buf[h->head % HIST_CAP] = v;
    h->head++;
    if (h->count < HIST_CAP) {
        h->count++;
    }
}

size_t hist_count(const history_t *h) { return h->count; }

size_t hist_snapshot(const history_t *h, int32_t *out) {
    const uint32_t oldest = h->head - h->count;
    for (uint32_t i = 0; i < h->count; i++) {
        out[i] = h->buf[(oldest + i) % HIST_CAP];
    }
    return h->count;
}

/* ============ CHECKS (same as exercise.c) ============ */

static int failures = 0;

static int check_eq(uintmax_t got, uintmax_t want, int line) {
    if (got != want) {
        printf("      line %d: got %jd, expected %jd\n", line, (intmax_t)got, (intmax_t)want);
        failures++;
        return 0;
    }
    return 1;
}

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

static void test_partial_fill_in_order(void) {
    history_t h;
    hist_init(&h);
    hist_push(&h, 1);
    hist_push(&h, 2);
    hist_push(&h, 3);
    int32_t out[HIST_CAP] = {0};
    check_eq((uintmax_t)hist_snapshot(&h, out), 3, __LINE__);
    check_eq((uintmax_t)out[0], 1, __LINE__);
    check_eq((uintmax_t)out[2], 3, __LINE__);
}

static void test_overwrites_oldest(void) {
    history_t h;
    hist_init(&h);
    for (int32_t i = 1; i <= 20; i++) {
        hist_push(&h, i);
    }
    check_eq((uintmax_t)hist_count(&h), (uintmax_t)HIST_CAP, __LINE__);
    int32_t out[HIST_CAP] = {0};
    check_eq((uintmax_t)hist_snapshot(&h, out), (uintmax_t)HIST_CAP, __LINE__);
    for (unsigned i = 0; i < HIST_CAP; i++) {
        /* the last 8 values, oldest first */
        check_eq((uintmax_t)out[i], (uintmax_t)(13 + (int32_t)i), __LINE__);
    }
}

static void test_empty(void) {
    history_t h;
    hist_init(&h);
    int32_t out[HIST_CAP] = {0};
    check_eq((uintmax_t)hist_snapshot(&h, out), 0, __LINE__);
}

int main(void) {
    run("partial fill in order", test_partial_fill_in_order);
    run("overwrites oldest", test_overwrites_oldest);
    run("empty", test_empty);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
