/*
 * Solution 05 - Zero-copy bulk access for DMA
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread solution.c -o solution && ./solution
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

/* ===================== SOLUTION ===================== */

_Static_assert((BYTERING_CAP & (BYTERING_CAP - 1u)) == 0u, "capacity must be a power of two");

void br_init(bytering_t *r) {
    atomic_init(&r->head, 0u);
    atomic_init(&r->tail, 0u);
}

size_t br_write_region(bytering_t *r, uint8_t **p) {
    const unsigned head = atomic_load_explicit(&r->head, memory_order_relaxed);
    const unsigned tail = atomic_load_explicit(&r->tail, memory_order_acquire);
    const size_t free_space = BYTERING_CAP - (size_t)(head - tail);
    const size_t offset = head & (BYTERING_CAP - 1u);
    const size_t to_end = BYTERING_CAP - offset;
    *p = &r->buf[offset];
    return free_space < to_end ? free_space : to_end;
}

void br_write_commit(bytering_t *r, size_t n) {
    const unsigned head = atomic_load_explicit(&r->head, memory_order_relaxed);
    atomic_store_explicit(&r->head, head + (unsigned)n, memory_order_release);
}

size_t br_read_region(bytering_t *r, const uint8_t **p) {
    const unsigned tail = atomic_load_explicit(&r->tail, memory_order_relaxed);
    const unsigned head = atomic_load_explicit(&r->head, memory_order_acquire);
    const size_t readable = (size_t)(head - tail);
    const size_t offset = tail & (BYTERING_CAP - 1u);
    const size_t to_end = BYTERING_CAP - offset;
    *p = &r->buf[offset];
    return readable < to_end ? readable : to_end;
}

void br_read_commit(bytering_t *r, size_t n) {
    const unsigned tail = atomic_load_explicit(&r->tail, memory_order_relaxed);
    atomic_store_explicit(&r->tail, tail + (unsigned)n, memory_order_release);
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
