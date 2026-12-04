/*
 * Exercise 04 - core (30-40 min) - A sequence lock for a pose estimate
 *
 * The state estimator (one writer) updates the robot's pose at 1 kHz. Many readers (the
 * controller, telemetry, logging) need a consistent snapshot of x, y, yaw and the timestamp.
 * They must never block the writer and never see x from one update and y from the next. A
 * seqlock gives exactly that:
 *
 *      writer:  seq++ (odd = write in progress) ; write fields ; seq++ (even = stable)
 *      reader:  do { s1 = seq (wait while odd) ; copy fields ; s2 = seq } while (s1 != s2)
 *
 *     typedef struct { int32_t x_mm, y_mm, yaw_mrad; uint32_t stamp; } pose_t;
 *     typedef struct {
 *         atomic_uint seq;
 *         atomic_int x_mm, y_mm, yaw_mrad;   // fields are relaxed atomics: no data race even
 *         atomic_uint stamp;                 // when a reader overlaps a write
 *     } seqlock_pose_t;
 *
 *     void seqlock_init(seqlock_pose_t *s);
 *     void pose_write(seqlock_pose_t *s, const pose_t *p);   // single writer only
 *     void pose_read(seqlock_pose_t *s, pose_t *out);        // any number of readers, retries
 *
 * RULES
 *   - Writer: load seq (relaxed), store seq + 1 (relaxed), then atomic_thread_fence(release),
 *     then the fields (relaxed), then store seq + 2 with release.
 *   - Reader: load seq with acquire (retry while odd), read the fields (relaxed), then
 *     atomic_thread_fence(acquire), then load seq (relaxed) and retry if it changed.
 *   - TSan-clean under --preset tsan.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#define _POSIX_C_SOURCE 200809L

#include <pthread.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

typedef struct {
    int32_t x_mm, y_mm, yaw_mrad;
    uint32_t stamp;
} pose_t;
typedef struct {
    atomic_uint seq;
    atomic_int x_mm, y_mm, yaw_mrad;
    atomic_uint stamp;
} seqlock_pose_t;

/* ===================== YOUR CODE ===================== */

void seqlock_init(seqlock_pose_t *s) {
    atomic_init(&s->seq, 0u);
    atomic_init(&s->x_mm, 0);
    atomic_init(&s->y_mm, 0);
    atomic_init(&s->yaw_mrad, 0);
    atomic_init(&s->stamp, 0u);
}

/* TODO: add the sequence protocol. Without it readers can mix two updates. */
void pose_write(seqlock_pose_t *s, const pose_t *p) {
    atomic_store_explicit(&s->x_mm, p->x_mm, memory_order_relaxed);
    atomic_store_explicit(&s->y_mm, p->y_mm, memory_order_relaxed);
    atomic_store_explicit(&s->yaw_mrad, p->yaw_mrad, memory_order_relaxed);
    atomic_store_explicit(&s->stamp, p->stamp, memory_order_relaxed);
}

void pose_read(seqlock_pose_t *s, pose_t *out) {
    out->x_mm = atomic_load_explicit(&s->x_mm, memory_order_relaxed);
    out->y_mm = atomic_load_explicit(&s->y_mm, memory_order_relaxed);
    out->yaw_mrad = atomic_load_explicit(&s->yaw_mrad, memory_order_relaxed);
    out->stamp = atomic_load_explicit(&s->stamp, memory_order_relaxed);
}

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

enum { UPDATES = 300000 };
static seqlock_pose_t s_pose;
static atomic_bool s_stop;

static void *estimator(void *arg) {
    (void)arg;
    for (uint32_t k = 1; k <= UPDATES; k++) {
        const pose_t p = {(int32_t)k, 2 * (int32_t)k, -(int32_t)k, k};
        pose_write(&s_pose, &p);
    }
    atomic_store(&s_stop, true);
    return NULL;
}

typedef struct {
    int torn;
    int backwards;
    uint32_t last;
} reader_result_t;

static void *controller(void *arg) {
    reader_result_t *r = arg;
    uint32_t last = 0;
    while (!atomic_load(&s_stop)) {
        pose_t p;
        pose_read(&s_pose, &p);
        r->torn += (p.x_mm != (int32_t)p.stamp || p.y_mm != 2 * (int32_t)p.stamp ||
                    p.yaw_mrad != -(int32_t)p.stamp);
        r->backwards += (p.stamp < last);
        last = p.stamp;
    }
    r->last = last;
    return NULL;
}

static void test_snapshots_are_consistent_and_monotonic(void) {
    seqlock_init(&s_pose);
    reader_result_t res[3] = {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}};
    pthread_t w;
    pthread_t r[3];
    for (int i = 0; i < 3; i++) {
        pthread_create(&r[i], NULL, controller, &res[i]);
    }
    pthread_create(&w, NULL, estimator, NULL);
    pthread_join(w, NULL);
    for (int i = 0; i < 3; i++) {
        pthread_join(r[i], NULL);
        check_eq((uintmax_t)res[i].torn, 0, __LINE__);
        check_eq((uintmax_t)res[i].backwards, 0, __LINE__);
    }
    pose_t final;
    pose_read(&s_pose, &final);
    check_eq((uintmax_t)final.stamp, (uintmax_t)UPDATES, __LINE__);
    check_eq((uintmax_t)(atomic_load(&s_pose.seq) % 2u), 0u, __LINE__);
    /* the protocol ran on every write */
    check_eq((uintmax_t)atomic_load(&s_pose.seq), (uintmax_t)(2u * UPDATES), __LINE__);
}

int main(void) {
    run("snapshots are consistent and monotonic", test_snapshots_are_consistent_and_monotonic);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Why must the fields be atomics? A reader does read while the writer writes, that's the
 *    design. With plain fields that's a data race (UB), even though the retry discards the value.
 *
 * 2. The release fence after the first increment keeps the field stores from moving before the odd
 *    seq store. The acquire fence keeps the field loads from moving after the second seq load.
 *
 * 3. Readers can starve if the writer writes continuously. That's fine for a periodic estimator. A
 *    seqlock is not for write-heavy data.
 *
 * FOLLOW-UP QUESTIONS
 *   - Seqlock vs reader-writer lock vs double buffering: latency, writer starvation, memory.
 *   - How does the Linux kernel use seqlocks for jiffies and the timekeeping clock?
 */
