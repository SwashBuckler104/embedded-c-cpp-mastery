/*
 * Solution 03 - Publish a configuration by pointer (release/acquire)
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
    float kp, ki, kd;
    uint32_t version;
    uint32_t checksum;
} config_t;

/* ===================== SOLUTION ===================== */

static config_t s_buf[2];
static _Atomic(const config_t *) s_current;

void config_init(const config_t *initial) {
    s_buf[0] = *initial;
    atomic_store_explicit(&s_current, &s_buf[0], memory_order_release);
}

void config_publish(const config_t *next) {
    /* Only this writer changes s_current, so relaxed is enough to read it here. */
    const config_t *cur = atomic_load_explicit(&s_current, memory_order_relaxed);
    config_t *spare = (cur == &s_buf[0]) ? &s_buf[1] : &s_buf[0];
    *spare = *next; /* plain stores into the unpublished buffer */
    atomic_store_explicit(&s_current, spare, memory_order_release); /* publish */
}

const config_t *config_current(void) {
    return atomic_load_explicit(&s_current, memory_order_acquire);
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

static uint32_t sum_of(const config_t *c) {
    return (uint32_t)(c->kp * 1000.0f) + (uint32_t)(c->ki * 1000.0f) +
           (uint32_t)(c->kd * 1000.0f) + c->version;
}

static config_t make(uint32_t v) {
    config_t c = {(float)v * 0.001f, (float)v * 0.002f, (float)v * 0.003f, v, 0};
    c.checksum = sum_of(&c);
    return c;
}

enum { VERSIONS = 3000 };
static atomic_uint s_reader_seen; /* last version the reader finished with */
static atomic_bool s_stop;
static atomic_int s_bad;

static void *reader(void *arg) {
    (void)arg;
    uint32_t last = 0;
    while (!atomic_load(&s_stop)) {
        const config_t *c = config_current();
        if (c->checksum != sum_of(c) || c->version < last) {
            atomic_store(&s_bad, 1);
        }
        last = c->version;
        atomic_store(&s_reader_seen, last); /* hand-back: done with older buffers */
    }
    return NULL;
}

static void test_readers_never_see_partial_configs(void) {
    config_t c0 = make(0);
    config_init(&c0);
    pthread_t r;
    pthread_create(&r, NULL, reader, NULL);
    for (uint32_t v = 1; v <= VERSIONS; v++) {
        /* reuse the spare buffer only once the reader moved past version v-1's predecessor */
        while (atomic_load(&s_reader_seen) + 1u < v) {
            sched_yield();
        }
        config_t next = make(v);
        config_publish(&next);
    }
    while (atomic_load(&s_reader_seen) != VERSIONS) {
        sched_yield();
    }
    atomic_store(&s_stop, true);
    pthread_join(r, NULL);
    check_eq((uintmax_t)atomic_load(&s_bad), 0, __LINE__);
    check_eq((uintmax_t)config_current()->version, (uintmax_t)VERSIONS, __LINE__);
}

int main(void) {
    run("readers never see partial configs", test_readers_never_see_partial_configs);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
