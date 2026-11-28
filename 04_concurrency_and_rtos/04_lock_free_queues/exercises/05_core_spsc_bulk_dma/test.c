#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <sched.h>
#include <unistd.h>

#include "api.h"
#include "emb_test.h"

__attribute__((constructor)) static void arm_watchdog(void) { alarm(30); }

static bytering_t s_r;
enum { TOTAL = 400000 };

TEST(regions_stop_at_the_array_end) {
    br_init(&s_r);
    uint8_t *w;
    CHECK_EQ(br_write_region(&s_r, &w), BYTERING_CAP);
    CHECK_EQ_PTR(w, s_r.buf);
    br_write_commit(&s_r, 200);
    const uint8_t *rd;
    CHECK_EQ(br_read_region(&s_r, &rd), 200);
    br_read_commit(&s_r, 150);
    /* free = 206 but only 56 bytes until the end are contiguous */
    CHECK_EQ(br_write_region(&s_r, &w), BYTERING_CAP - 200);
    CHECK_EQ_PTR(w, s_r.buf + 200);
    br_write_commit(&s_r, BYTERING_CAP - 200);
    CHECK_EQ(br_write_region(&s_r, &w), 150); /* the wrapped part, from the start */
    CHECK_EQ_PTR(w, s_r.buf);
    CHECK_EQ(br_read_region(&s_r, &rd), BYTERING_CAP - 150); /* 50 + 56 readable up to the end */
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

TEST(concurrent_random_chunks_stream_intact) {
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
    CHECK_EQ(bad, 0);
}
