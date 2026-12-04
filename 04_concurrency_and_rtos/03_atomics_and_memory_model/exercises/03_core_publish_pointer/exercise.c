/*
 * Exercise 03 - core (20 min) - Publish a configuration by pointer (release/acquire)
 *
 * A control loop reads its gains from a config_t. A supervisor thread occasionally builds a new
 * configuration in a spare buffer and publishes it by swapping one atomic pointer. Readers
 * never block and never see a half-written configuration. This is the core of read-copy-update
 * (RCU) and of the double/triple buffering used between a planner and a controller.
 *
 *     typedef struct { float kp, ki, kd; uint32_t version; uint32_t checksum; } config_t;
 *
 *     void config_init(const config_t *initial);
 *     // Writer (one thread): copy *next into the spare buffer, then publish it.
 *     void config_publish(const config_t *next);
 *     // Reader (any thread): a pointer to the current, fully written configuration.
 *     const config_t *config_current(void);
 *
 * RULES
 *   - Two static buffers and an _Atomic(const config_t *). No locks.
 *   - Publish with memory_order_release, read with memory_order_acquire.
 *   - One writer, and the writer may reuse a buffer only after the readers are done with it. The
 *     checks model that with a hand-back counter. Real systems use RCU grace periods or a third
 *     buffer.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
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

/* ===================== YOUR CODE ===================== */

static config_t s_buf[2];
static const config_t *s_current; /* TODO: a plain pointer: racy publication */

void config_init(const config_t *initial) {
    s_buf[0] = *initial;
    s_current = &s_buf[0];
}

void config_publish(const config_t *next) {
    config_t *spare = (s_current == &s_buf[0]) ? &s_buf[1] : &s_buf[0];
    *spare = *next;
    s_current = spare;
}

const config_t *config_current(void) { return s_current; }

/* ============ CHECKS (no need to edit below) ============ */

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

/*
 * HINTS (read one at a time)
 *
 * 1. Writer: pick the buffer that is not current, fill it with plain stores, then
 *    atomic_store_explicit(&s_current, buf, memory_order_release).
 *
 * 2. Reader: atomic_load_explicit(&s_current, memory_order_acquire). Every field write that came
 *    before the release is now visible.
 *
 * 3. Why not memory_order_relaxed for the pointer? The reader could see the new pointer but stale
 *    field values. On ARM that really happens. TSan reports it as a race on the fields.
 */
