/*
 * Solution 03 - Find the bug: publishing data with a volatile flag
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread solution.c -o solution && ./solution
 */

#define _POSIX_C_SOURCE 200809L

#include <pthread.h>
#include <sched.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

typedef struct {
    int32_t x, y, z;
    uint32_t seq;
} sample_t;

/* ===================== SOLUTION ===================== */

static sample_t s_slot;
static atomic_bool s_full;

void mailbox_publish(const sample_t *s) {
    /* acquire: the consumer's copy of the previous sample happens-before our overwrite */
    while (atomic_load_explicit(&s_full, memory_order_acquire)) {
        sched_yield();
    }
    s_slot = *s;
    /* release: the sample writes above become visible before the flag */
    atomic_store_explicit(&s_full, true, memory_order_release);
}

bool mailbox_take(sample_t *out) {
    /* acquire: seeing `true` guarantees we also see the producer's sample writes */
    if (!atomic_load_explicit(&s_full, memory_order_acquire)) {
        return false;
    }
    *out = s_slot;
    atomic_store_explicit(&s_full, false, memory_order_release);
    return true;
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

enum { N = 20000 };

static void *producer(void *arg) {
    (void)arg;
    for (uint32_t i = 1; i <= N; i++) {
        const sample_t s = {(int32_t)i, 2 * (int32_t)i, -3 * (int32_t)i, i};
        mailbox_publish(&s);
    }
    return NULL;
}

static void test_every_sample_whole_and_in_order(void) {
    pthread_t t;
    pthread_create(&t, NULL, producer, NULL);
    uint32_t expect = 1;
    int torn = 0;
    int out_of_order = 0;
    while (expect <= N) {
        sample_t s;
        if (mailbox_take(&s)) {
            const int32_t q = (int32_t)s.seq;
            torn += (s.x != q || s.y != 2 * q || s.z != -3 * q);
            out_of_order += (s.seq != expect);
            expect++;
        } else {
            sched_yield();
        }
    }
    pthread_join(t, NULL);
    check_eq((uintmax_t)torn, 0, __LINE__);
    check_eq((uintmax_t)out_of_order, 0, __LINE__);
}

int main(void) {
    run("every sample whole and in order", test_every_sample_whole_and_in_order);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
