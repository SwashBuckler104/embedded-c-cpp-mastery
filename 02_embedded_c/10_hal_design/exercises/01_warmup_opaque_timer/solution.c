/*
 * Solution 01 - An opaque software-timer module
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define SWTIMER_POOL 4u

typedef struct swtimer swtimer_t;
typedef void (*swtimer_cb_t)(void *ctx);

/* ===================== SOLUTION ===================== */

struct swtimer {
    bool live;
    uint32_t period_ms;
    uint32_t accumulated_ms;
    swtimer_cb_t cb;
    void *ctx;
};

static struct swtimer s_pool[SWTIMER_POOL];

swtimer_t *swtimer_create(uint32_t period_ms, swtimer_cb_t cb, void *ctx) {
    if (period_ms == 0u || cb == NULL) {
        return NULL;
    }
    for (size_t i = 0; i < SWTIMER_POOL; i++) {
        if (!s_pool[i].live) {
            s_pool[i] = (struct swtimer){true, period_ms, 0, cb, ctx};
            return &s_pool[i];
        }
    }
    return NULL;
}

static bool from_pool(const swtimer_t *t) {
    for (size_t i = 0; i < SWTIMER_POOL; i++) {
        if (t == &s_pool[i]) { /* equality is defined for any two pointers */
            return true;
        }
    }
    return false;
}

int swtimer_destroy(swtimer_t *t) {
    if (t == NULL || !from_pool(t) || !t->live) {
        return -1;
    }
    t->live = false;
    return 0;
}

void swtimer_advance(uint32_t elapsed_ms) {
    for (size_t i = 0; i < SWTIMER_POOL; i++) {
        struct swtimer *t = &s_pool[i];
        if (!t->live) {
            continue;
        }
        t->accumulated_ms += elapsed_ms;
        while (t->live && t->accumulated_ms >= t->period_ms) {
            t->accumulated_ms -= t->period_ms;
            t->cb(t->ctx); /* the callback may destroy its own timer */
        }
    }
}

unsigned swtimer_live_count(void) {
    unsigned n = 0;
    for (size_t i = 0; i < SWTIMER_POOL; i++) {
        n += s_pool[i].live ? 1u : 0u;
    }
    return n;
}

/* ============ CHECKS (same as exercise.c) ============ */

static int failures = 0;

static int check(int ok, int line) {
    if (!ok) {
        printf("      line %d: check failed\n", line);
        failures++;
    }
    return ok;
}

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

static void count(void *ctx) { (*(unsigned *)ctx)++; }

static swtimer_t *s_self;
static unsigned s_self_fired;
static void one_shot(void *ctx) {
    (void)ctx;
    s_self_fired++;
    swtimer_destroy(s_self);
}

static void destroy_all(swtimer_t **t, size_t n) {
    for (size_t i = 0; i < n; i++) {
        swtimer_destroy(t[i]);
    }
}

static void test_periodic_firing_with_carry(void) {
    unsigned a = 0, b = 0;
    swtimer_t *t[2] = {swtimer_create(10, count, &a), swtimer_create(25, count, &b)};
    if (!check(t[0] != NULL && t[1] != NULL, __LINE__)) return;
    check(t[0] != t[1], __LINE__);
    check_eq((uintmax_t)swtimer_live_count(), 2u, __LINE__);
    for (int i = 0; i < 20; i++) {
        swtimer_advance(5); /* 100 ms in 5 ms steps */
    }
    check_eq((uintmax_t)a, 10u, __LINE__);
    check_eq((uintmax_t)b, 4u, __LINE__);
    swtimer_advance(25); /* one big step: 10 ms timer fires twice, 25 ms timer once */
    check_eq((uintmax_t)a, 12u, __LINE__);
    check_eq((uintmax_t)b, 5u, __LINE__);
    swtimer_advance(5); /* 5 ms carried over + 5 = another 10 ms period */
    check_eq((uintmax_t)a, 13u, __LINE__);
    destroy_all(t, 2);
    check_eq((uintmax_t)swtimer_live_count(), 0u, __LINE__);
}

static void test_invalid_arguments_and_pool_limit(void) {
    unsigned n = 0;
    check(swtimer_create(0, count, &n) == NULL, __LINE__);
    check(swtimer_create(10, NULL, &n) == NULL, __LINE__);
    swtimer_t *t[SWTIMER_POOL];
    for (size_t i = 0; i < SWTIMER_POOL; i++) {
        t[i] = swtimer_create(10, count, &n);
        if (!check(t[i] != NULL, __LINE__)) return;
    }
    check(swtimer_create(10, count, &n) == NULL, __LINE__);
    destroy_all(t, SWTIMER_POOL);
}

static void test_bad_handles_are_rejected(void) {
    unsigned n = 0;
    swtimer_t *t = swtimer_create(10, count, &n);
    if (!check(t != NULL, __LINE__)) return;
    check_eq((uintmax_t)swtimer_destroy(t), 0, __LINE__);
    check_eq((uintmax_t)swtimer_destroy(t), (uintmax_t)(-1), __LINE__); /* double destroy */
    check_eq((uintmax_t)swtimer_destroy(NULL), (uintmax_t)(-1), __LINE__);
    static uint64_t not_a_timer[8];
    check_eq((uintmax_t)swtimer_destroy((swtimer_t *)(void *)not_a_timer), (uintmax_t)(-1),
             __LINE__);
    check_eq((uintmax_t)swtimer_live_count(), 0u, __LINE__);
}

static void test_callback_may_destroy_its_own_timer(void) {
    s_self_fired = 0;
    s_self = swtimer_create(10, one_shot, NULL);
    if (!check(s_self != NULL, __LINE__)) return;
    swtimer_advance(50); /* would fire 5 times, but the first call destroys it */
    check_eq((uintmax_t)s_self_fired, 1u, __LINE__);
    check_eq((uintmax_t)swtimer_live_count(), 0u, __LINE__);
}

int main(void) {
    run("periodic firing with carry", test_periodic_firing_with_carry);
    run("invalid arguments and pool limit", test_invalid_arguments_and_pool_limit);
    run("bad handles are rejected", test_bad_handles_are_rejected);
    run("callback may destroy its own timer", test_callback_may_destroy_its_own_timer);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
