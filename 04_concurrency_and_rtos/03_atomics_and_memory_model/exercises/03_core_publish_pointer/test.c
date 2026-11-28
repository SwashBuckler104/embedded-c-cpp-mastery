#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <sched.h>
#include <stdatomic.h>
#include <stdbool.h>

#include "api.h"
#include "emb_test.h"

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

TEST(readers_never_see_partial_configs) {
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
    CHECK_EQ(atomic_load(&s_bad), 0);
    CHECK_EQ(config_current()->version, VERSIONS);
}
