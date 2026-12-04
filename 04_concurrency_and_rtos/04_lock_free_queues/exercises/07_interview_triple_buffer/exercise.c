/*
 * Exercise 07 - interview (35-45 min) - A wait-free triple buffer (latest value wins)
 *
 * A planner produces trajectories at 20 Hz, and a 1 kHz controller always wants the most recent
 * complete one. A queue is wrong here: the controller would process stale entries. A lock is
 * wrong too: the controller must never wait. A triple buffer solves it with three slots and one
 * atomic word:
 *
 *      slots:   [ A ]  [ B ]  [ C ]
 *      roles:   writer owns one ("back"), reader owns one ("front"),
 *               one is "middle" (the latest published)
 *      publish: writer swaps back <-> middle (atomically) and marks the middle "fresh"
 *      read:    if middle is fresh, the reader swaps front <-> middle; then reads front
 *
 * Both operations are a single atomic exchange, so both sides are wait-free.
 *
 *     typedef struct { float waypoints[16]; uint32_t seq; } traj_t;
 *     typedef struct {
 *         traj_t slot[3];
 *         atomic_uint middle;   // bits 0-1: index of the middle slot; bit 2: fresh flag
 *         unsigned back;        // writer-private index
 *         unsigned front;       // reader-private index
 *     } triple_buf_t;
 *
 *     void tb_init(triple_buf_t *t);
 *     traj_t *tb_back(triple_buf_t *t);            // writer: the slot to fill
 *     void    tb_publish(triple_buf_t *t);          // writer: make it the latest
 *     // Reader: the latest published trajectory (or the previous one if nothing new).
 *     // *fresh is set true if this call picked up a new one.
 *     const traj_t *tb_read(triple_buf_t *t, bool *fresh);
 *
 * RULES
 *   - One atomic_exchange per publish, and at most one per read. Writer: release. Reader:
 *     acquire. Use acq_rel on exchanges that do both jobs.
 *   - The writer never writes the slot the reader is reading, and the reader never sees a partly
 *     written slot (the checks test a checksum per trajectory, under TSan).
 *   - The reader sees sequence numbers that never go backwards.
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
    float waypoints[16];
    uint32_t seq;
} traj_t;
typedef struct {
    traj_t slot[3];
    atomic_uint middle;
    unsigned back;
    unsigned front;
} triple_buf_t;

/* ===================== YOUR CODE ===================== */

void tb_init(triple_buf_t *t) {
    t->back = 0;
    atomic_init(&t->middle, 1u);
    t->front = 2;
    t->slot[0].seq = t->slot[1].seq = t->slot[2].seq = 0;
}

traj_t *tb_back(triple_buf_t *t) { return &t->slot[t->back]; }

void tb_publish(triple_buf_t *t) { (void)t; /* TODO */ }

const traj_t *tb_read(triple_buf_t *t, bool *fresh) {
    *fresh = false; /* TODO */
    return &t->slot[t->front];
}

/* ============ CHECKS (no need to edit below) ============ */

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

static triple_buf_t s_tb;
static atomic_bool s_done;
enum { PUBLISHES = 100000 };

static float checksum(const traj_t *t) {
    float s = 0.0f;
    for (int i = 0; i < 16; i++) {
        s += t->waypoints[i];
    }
    return s;
}

static void *planner(void *arg) {
    (void)arg;
    for (uint32_t k = 1; k <= PUBLISHES; k++) {
        traj_t *b = tb_back(&s_tb);
        for (int i = 0; i < 16; i++) {
            b->waypoints[i] = (float)(k % 1000u);
        }
        b->seq = k;
        tb_publish(&s_tb);
    }
    atomic_store(&s_done, true);
    return NULL;
}

static void test_single_threaded_latest_wins(void) {
    tb_init(&s_tb);
    bool fresh = true;
    check_eq((uintmax_t)tb_read(&s_tb, &fresh)->seq, 0u, __LINE__);
    check(!fresh, __LINE__);
    for (uint32_t k = 1; k <= 3; k++) {
        tb_back(&s_tb)->seq = k;
        tb_publish(&s_tb);
    }
    const traj_t *t = tb_read(&s_tb, &fresh);
    check(fresh, __LINE__);
    check_eq((uintmax_t)t->seq, 3u, __LINE__); /* intermediate versions are skipped */
    t = tb_read(&s_tb, &fresh);
    check(!fresh, __LINE__);
    check_eq((uintmax_t)t->seq, 3u, __LINE__);
}

static void test_controller_never_sees_torn_or_older_data(void) {
    tb_init(&s_tb);
    atomic_store(&s_done, false);
    pthread_t p;
    pthread_create(&p, NULL, planner, NULL);
    uint32_t last = 0;
    int torn = 0;
    int backwards = 0;
    bool finished = false;
    while (!finished) {
        finished = atomic_load(&s_done);
        bool fresh;
        const traj_t *t = tb_read(&s_tb, &fresh);
        if (t->seq != 0u) {
            torn += (checksum(t) != 16.0f * (float)(t->seq % 1000u));
        }
        backwards += (t->seq < last);
        last = t->seq;
    }
    pthread_join(p, NULL);
    bool fresh;
    check_eq((uintmax_t)tb_read(&s_tb, &fresh)->seq, (uintmax_t)((uint32_t)PUBLISHES), __LINE__);
    check_eq((uintmax_t)torn, 0, __LINE__);
    check_eq((uintmax_t)backwards, 0, __LINE__);
}

int main(void) {
    run("single threaded latest wins", test_single_threaded_latest_wins);
    run("controller never sees torn or older data", test_controller_never_sees_torn_or_older_data);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Initial state: back = 0, middle = 1 (not fresh), front = 2.
 *
 * 2. Publish: old = atomic_exchange(&middle, back | FRESH), then back = old & 3. The writer gets
 *    the previous middle slot back as its new back buffer.
 *
 * 3. Read: if middle has FRESH set, old = atomic_exchange(&middle, front) (clearing fresh), then
 *    front = old & 3. Use acq_rel so you see the writer's slot contents.
 *
 * FOLLOW-UP QUESTIONS
 *   - Why three buffers and not two? (With two, the writer would have to wait for the reader to
 *     release one.)
 *   - What does the reader do if the writer stalls? (Keeps using the last front, and checks seq
 *     age for staleness.)
 *   - Where else does this appear? (Display frame buffers, ROS 2 "latest only" QoS with depth 1,
 *     lock-free state sharing between a camera ISR and processing.)
 */
