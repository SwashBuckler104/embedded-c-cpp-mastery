/*
 * Solution 07 - Zero-copy buffer ownership for a camera pipeline
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread solution.c -o solution && ./solution
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/* Zero-copy frame pipeline: frames are never copied; ownership of each buffer moves instead.
 *
 *   FREE ──camera_acquire──► CAMERA ──camera_done──► READY ──cpu_take──► CPU ──cpu_done──► ACCEL
 *    ▲                                                 │                                     │
 *    │                              (camera_acquire drops the oldest READY frame             │
 *    │                               if no buffer is FREE: the camera never waits)           │
 *    └──────────────────────────────────── accel_done ◄──────────────────────────────────────┘
 */
#define NBUF 4

typedef enum { BUF_FREE, BUF_CAMERA, BUF_READY, BUF_CPU, BUF_ACCEL } buf_state_t;

typedef struct {
    buf_state_t state[NBUF];
    uint32_t seq[NBUF];  /* order in which READY frames were completed */
    uint32_t next_seq;
    uint32_t dropped;    /* READY frames recycled because the camera needed a buffer */
} frame_pool_t;

/* ===================== SOLUTION ===================== */

/* In firmware these calls come from different contexts (camera DMA interrupt, a task, the
 * accelerator's completion interrupt), so each body would run inside a short critical section
 * (interrupts masked) or behind a mutex. The state machine itself is the point here. */

void pool_init(frame_pool_t *p) {
    for (int i = 0; i < NBUF; i++) {
        p->state[i] = BUF_FREE;
        p->seq[i] = 0;
    }
    p->next_seq = 0;
    p->dropped = 0;
}

static int oldest_ready(const frame_pool_t *p) {
    int best = -1;
    for (int i = 0; i < NBUF; i++) {
        /* Compare by distance from next_seq so the order survives sequence wraparound. */
        if (p->state[i] == BUF_READY &&
            (best < 0 || p->next_seq - p->seq[i] > p->next_seq - p->seq[best])) {
            best = i;
        }
    }
    return best;
}

/* A buffer for the camera to fill: a FREE one (lowest index first), else the OLDEST READY frame
 * (counted as dropped). -1 if every buffer is in CAMERA, CPU or ACCEL. */
int pool_camera_acquire(frame_pool_t *p) {
    for (int i = 0; i < NBUF; i++) {
        if (p->state[i] == BUF_FREE) {
            p->state[i] = BUF_CAMERA;
            return i;
        }
    }
    /* Never stall the camera: a stale frame is worth less than the next one. */
    const int victim = oldest_ready(p);
    if (victim >= 0) {
        p->state[victim] = BUF_CAMERA;
        p->dropped++;
    }
    return victim;
}

static bool move(frame_pool_t *p, int id, buf_state_t from, buf_state_t to) {
    if (id < 0 || id >= NBUF || p->state[id] != from) {
        return false; /* a double release or a stale id: refuse, don't corrupt */
    }
    p->state[id] = to;
    return true;
}

bool pool_camera_done(frame_pool_t *p, int id) {
    if (!move(p, id, BUF_CAMERA, BUF_READY)) {
        return false;
    }
    p->seq[id] = p->next_seq++;
    return true;
}

/* Each of these moves buffer `id` along one arrow. If `id` is out of range or not in the state
 * the arrow starts from, they return false and change nothing. */
int pool_cpu_take(frame_pool_t *p) {
    const int id = oldest_ready(p);
    if (id >= 0) {
        p->state[id] = BUF_CPU;
    }
    return id;
}

bool pool_cpu_done(frame_pool_t *p, int id) { return move(p, id, BUF_CPU, BUF_ACCEL); }

bool pool_accel_done(frame_pool_t *p, int id) { return move(p, id, BUF_ACCEL, BUF_FREE); }

unsigned pool_count(const frame_pool_t *p, buf_state_t s) {
    unsigned n = 0;
    for (int i = 0; i < NBUF; i++) {
        n += p->state[i] == s ? 1u : 0u;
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

static void test_one_frame_through_the_pipeline(void) {
    frame_pool_t p;
    pool_init(&p);
    const int b = pool_camera_acquire(&p);
    if (!check_eq((uintmax_t)b, 0, __LINE__)) return;
    check_eq((uintmax_t)pool_cpu_take(&p), (uintmax_t)(-1), __LINE__); /* nothing READY yet */
    if (!check(pool_camera_done(&p, b), __LINE__)) return;
    if (!check_eq((uintmax_t)pool_cpu_take(&p), (uintmax_t)b, __LINE__)) return;
    if (!check(pool_cpu_done(&p, b), __LINE__)) return;
    check_eq((uintmax_t)pool_count(&p, BUF_ACCEL), 1u, __LINE__);
    if (!check(pool_accel_done(&p, b), __LINE__)) return;
    check_eq((uintmax_t)pool_count(&p, BUF_FREE), (uintmax_t)((unsigned)NBUF), __LINE__);
}

static void test_illegal_transitions_change_nothing(void) {
    frame_pool_t p;
    pool_init(&p);
    const int b = pool_camera_acquire(&p);
    if (!check(b >= 0, __LINE__)) return;
    check(!pool_cpu_done(&p, b), __LINE__);   /* CAMERA, not CPU */
    check(!pool_accel_done(&p, b), __LINE__); /* not ACCEL */
    check(!pool_camera_done(&p, -1), __LINE__);
    check(!pool_camera_done(&p, NBUF), __LINE__);
    if (!check(pool_camera_done(&p, b), __LINE__)) return;
    check(!pool_camera_done(&p, b), __LINE__); /* twice */
    check_eq((uintmax_t)pool_count(&p, BUF_READY), 1u, __LINE__);
    check_eq((uintmax_t)pool_count(&p, BUF_FREE), (uintmax_t)((unsigned)NBUF - 1u), __LINE__);
    const int c = pool_cpu_take(&p);
    if (!check_eq((uintmax_t)c, (uintmax_t)b, __LINE__)) return;
    if (!check(pool_cpu_done(&p, c), __LINE__)) return;
    if (!check(pool_accel_done(&p, c), __LINE__)) return;
    check(!pool_accel_done(&p, c), __LINE__); /* double release */
    check_eq((uintmax_t)pool_count(&p, BUF_FREE), (uintmax_t)((unsigned)NBUF), __LINE__);
}

static void test_cpu_takes_frames_oldest_first(void) {
    frame_pool_t p;
    pool_init(&p);
    const int a = pool_camera_acquire(&p);
    const int b = pool_camera_acquire(&p);
    const int c = pool_camera_acquire(&p);
    if (!check(a >= 0 && b >= 0 && c >= 0, __LINE__)) return;
    if (!check(pool_camera_done(&p, b), __LINE__)) return; /* completion order: b, c, a */
    if (!check(pool_camera_done(&p, c), __LINE__)) return;
    if (!check(pool_camera_done(&p, a), __LINE__)) return;
    check_eq((uintmax_t)pool_cpu_take(&p), (uintmax_t)b, __LINE__);
    check_eq((uintmax_t)pool_cpu_take(&p), (uintmax_t)c, __LINE__);
    check_eq((uintmax_t)pool_cpu_take(&p), (uintmax_t)a, __LINE__);
}

static void test_camera_never_waits_it_drops_the_oldest_ready_frame(void) {
    frame_pool_t p;
    pool_init(&p);
    int ids[NBUF];
    for (int i = 0; i < NBUF; i++) {
        ids[i] = pool_camera_acquire(&p);
        if (!check(ids[i] >= 0, __LINE__)) return;
        if (!check(pool_camera_done(&p, ids[i]), __LINE__)) return; /* all READY: the CPU is slow */
    }
    const int reused = pool_camera_acquire(&p);
    check_eq((uintmax_t)reused, (uintmax_t)ids[0], __LINE__); /* the oldest frame is recycled */
    check_eq((uintmax_t)p.dropped, 1u, __LINE__);
    if (!check(pool_camera_done(&p, reused), __LINE__)) return;
    /* the CPU gets the oldest surviving frame */
    check_eq((uintmax_t)pool_cpu_take(&p), (uintmax_t)ids[1], __LINE__);
}

static void test_nothing_to_give_when_every_buffer_is_busy(void) {
    frame_pool_t p;
    pool_init(&p);
    for (int i = 0; i < NBUF; i++) {
        const int b = pool_camera_acquire(&p);
        if (!check(b >= 0, __LINE__)) return;
        if (!check(pool_camera_done(&p, b), __LINE__)) return;
        if (!check_eq((uintmax_t)pool_cpu_take(&p), (uintmax_t)b, __LINE__)) return;
        if (i % 2 == 0) {
            if (!check(pool_cpu_done(&p, b), __LINE__)) return; /* half in ACCEL, half in CPU */
        }
    }
    /* nothing FREE, nothing READY */
    check_eq((uintmax_t)pool_camera_acquire(&p), (uintmax_t)(-1), __LINE__);
    check_eq((uintmax_t)p.dropped, 0u, __LINE__);
}

int main(void) {
    run("one frame through the pipeline", test_one_frame_through_the_pipeline);
    run("illegal transitions change nothing", test_illegal_transitions_change_nothing);
    run("cpu takes frames oldest first", test_cpu_takes_frames_oldest_first);
    run("camera never waits it drops the oldest ready frame",
        test_camera_never_waits_it_drops_the_oldest_ready_frame);
    run("nothing to give when every buffer is busy",
        test_nothing_to_give_when_every_buffer_is_busy);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
