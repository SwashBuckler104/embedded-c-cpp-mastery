/*
 * Exercise 05 - core (30-40 min) - Zero-copy bulk access for DMA
 *
 * A UART or SPI DMA engine wants a contiguous region of memory to write into, not byte-by-byte
 * pushes. Extend the SPSC byte ring with a two-phase API: the producer asks for the largest
 * contiguous free region, lets "DMA" fill some of it, then commits. The consumer does the same
 * for reading. No data is copied in between.
 *
 *      buf:  [ r r r . . . . . . . r r ]     r = readable, . = free
 *                 tail^       head^           write region: from head to the END of the array
 *                                             (free space wraps, but a DMA transfer can't)
 *
 *     #define BYTERING_CAP 256u
 *     typedef struct {
 *         uint8_t buf[BYTERING_CAP];
 *         _Alignas(64) atomic_uint head;
 *         _Alignas(64) atomic_uint tail;
 *     } bytering_t;
 *
 *     void   br_init(bytering_t *r);
 *     // Producer: *p gets the start of the largest CONTIGUOUS free region; returns its length.
 *     size_t br_write_region(bytering_t *r, uint8_t **p);
 *     void   br_write_commit(bytering_t *r, size_t n);         // n <= the last region length
 *     // Consumer: the largest contiguous readable region.
 *     size_t br_read_region(bytering_t *r, const uint8_t **p);
 *     void   br_read_commit(bytering_t *r, size_t n);
 *
 * RULES
 *   - A contiguous region never crosses the end of the array. When the free or readable space
 *     wraps, report only the part up to the end. The next call returns the rest from the start.
 *   - Memory orders exactly as in the SPSC queue: commit with release, and read the other side's
 *     index with acquire.
 *   - TSan-clean with a producer and a consumer moving random-sized chunks.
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
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <unistd.h>

#define BYTERING_CAP 256u
typedef struct {
    uint8_t buf[BYTERING_CAP];
    _Alignas(64) atomic_uint head;
    _Alignas(64) atomic_uint tail;
} bytering_t;

/* ===================== YOUR CODE ===================== */

void br_init(bytering_t *r) {
    atomic_init(&r->head, 0u);
    atomic_init(&r->tail, 0u);
}

size_t br_write_region(bytering_t *r, uint8_t **p) {
    (void)r;
    *p = NULL;
    return 0; /* TODO */
}

void br_write_commit(bytering_t *r, size_t n) {
    (void)r;
    (void)n; /* TODO */
}

size_t br_read_region(bytering_t *r, const uint8_t **p) {
    (void)r;
    *p = NULL;
    return 0; /* TODO */
}

void br_read_commit(bytering_t *r, size_t n) {
    (void)r;
    (void)n; /* TODO */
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

static int check_ptr(const void *got, const void *want, int line) {
    if (got != want) {
        printf("      line %d: pointer is %p, expected %p\n", line, got, want);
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

__attribute__((constructor)) static void arm_watchdog(void) { alarm(30); }

static bytering_t s_r;
enum { TOTAL = 400000 };

static void test_regions_stop_at_the_array_end(void) {
    br_init(&s_r);
    uint8_t *w;
    check_eq((uintmax_t)br_write_region(&s_r, &w), (uintmax_t)BYTERING_CAP, __LINE__);
    check_ptr(w, s_r.buf, __LINE__);
    br_write_commit(&s_r, 200);
    const uint8_t *rd;
    check_eq((uintmax_t)br_read_region(&s_r, &rd), 200, __LINE__);
    br_read_commit(&s_r, 150);
    /* free = 206 but only 56 bytes until the end are contiguous */
    check_eq((uintmax_t)br_write_region(&s_r, &w), (uintmax_t)(BYTERING_CAP - 200), __LINE__);
    check_ptr(w, s_r.buf + 200, __LINE__);
    br_write_commit(&s_r, BYTERING_CAP - 200);
    /* the wrapped part, from the start */
    check_eq((uintmax_t)br_write_region(&s_r, &w), 150, __LINE__);
    check_ptr(w, s_r.buf, __LINE__);
    /* 50 + 56 readable up to the end */
    check_eq((uintmax_t)br_read_region(&s_r, &rd), (uintmax_t)(BYTERING_CAP - 150), __LINE__);
}

static void *dma_producer(void *arg) {
    (void)arg;
    uint32_t next = 0;
    unsigned seed = 1;
    while (next < TOTAL) {
        uint8_t *w;
        size_t n = br_write_region(&s_r, &w);
        if (n == 0) {
            sched_yield();
            continue;
        }
        seed = seed * 1103515245u + 12345u;
        const size_t chunk = 1u + (seed >> 16) % 40u;
        if (n > chunk) {
            n = chunk;
        }
        if (n > TOTAL - next) {
            n = TOTAL - next;
        }
        for (size_t i = 0; i < n; i++) {
            w[i] = (uint8_t)(next + i); /* "DMA" fills the region */
        }
        br_write_commit(&s_r, n);
        next += (uint32_t)n;
    }
    return NULL;
}

static void test_concurrent_random_chunks_stream_intact(void) {
    br_init(&s_r);
    pthread_t t;
    pthread_create(&t, NULL, dma_producer, NULL);
    uint32_t got = 0;
    int bad = 0;
    while (got < TOTAL) {
        const uint8_t *rd;
        const size_t n = br_read_region(&s_r, &rd);
        if (n == 0) {
            sched_yield();
            continue;
        }
        for (size_t i = 0; i < n; i++) {
            bad += (rd[i] != (uint8_t)(got + i));
        }
        br_read_commit(&s_r, n);
        got += (uint32_t)n;
    }
    pthread_join(t, NULL);
    check_eq((uintmax_t)bad, 0, __LINE__);
}

int main(void) {
    run("regions stop at the array end", test_regions_stop_at_the_array_end);
    run("concurrent random chunks stream intact", test_concurrent_random_chunks_stream_intact);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Free space is CAP - (head - tail). The contiguous part is min(free, CAP - (head & (CAP-1))).
 *
 * 2. Readable is head - tail. The contiguous part is min(readable, CAP - (tail & (CAP-1))).
 *
 * 3. Commit is just index += n with release. Make sure the DMA writes into the region complete
 *    before the commit. On real hardware that means waiting for the transfer-complete flag, plus a
 *    cache invalidate on an M7.
 *
 * FOLLOW-UP QUESTIONS
 *   - How does a UART receive DMA in circular mode map onto this? (The DMA counter register gives
 *     head, and the idle-line interrupt tells you when to read it.)
 *   - Why do many drivers use two fixed buffers (ping-pong) instead?
 */
