/*
 * Solution 04 - A sequence lock for a pose estimate
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread solution.c -o solution && ./solution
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

/* ===================== SOLUTION ===================== */

void seqlock_init(seqlock_pose_t *s) {
    atomic_init(&s->seq, 0u);
    atomic_init(&s->x_mm, 0);
    atomic_init(&s->y_mm, 0);
    atomic_init(&s->yaw_mrad, 0);
    atomic_init(&s->stamp, 0u);
}

void pose_write(seqlock_pose_t *s, const pose_t *p) {
    const unsigned seq = atomic_load_explicit(&s->seq, memory_order_relaxed);
    atomic_store_explicit(&s->seq, seq + 1u, memory_order_relaxed); /* odd: writing */
    atomic_thread_fence(memory_order_release); /* field stores stay after the odd seq */
    atomic_store_explicit(&s->x_mm, p->x_mm, memory_order_relaxed);
    atomic_store_explicit(&s->y_mm, p->y_mm, memory_order_relaxed);
    atomic_store_explicit(&s->yaw_mrad, p->yaw_mrad, memory_order_relaxed);
    atomic_store_explicit(&s->stamp, p->stamp, memory_order_relaxed);
    atomic_store_explicit(&s->seq, seq + 2u, memory_order_release); /* even: stable */
}

void pose_read(seqlock_pose_t *s, pose_t *out) {
    unsigned s1;
    unsigned s2;
    do {
        do {
            s1 = atomic_load_explicit(&s->seq, memory_order_acquire);
        } while ((s1 & 1u) != 0u); /* a write is in progress */
        out->x_mm = atomic_load_explicit(&s->x_mm, memory_order_relaxed);
        out->y_mm = atomic_load_explicit(&s->y_mm, memory_order_relaxed);
        out->yaw_mrad = atomic_load_explicit(&s->yaw_mrad, memory_order_relaxed);
        out->stamp = atomic_load_explicit(&s->stamp, memory_order_relaxed);
        atomic_thread_fence(memory_order_acquire); /* field loads stay before the re-check */
        s2 = atomic_load_explicit(&s->seq, memory_order_relaxed);
    } while (s1 != s2); /* a write overlapped: retry */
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
