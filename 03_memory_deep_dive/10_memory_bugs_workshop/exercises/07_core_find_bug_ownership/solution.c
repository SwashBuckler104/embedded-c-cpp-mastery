/*
 * Solution 07 - Find the bug: who frees the packet?
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    uint8_t len;
    uint8_t data[31];
} pkt_t;

pkt_t *pkt_alloc(void);
void pkt_free(pkt_t *p);
int radio_tx(pkt_t *p);

/* ===================== SOLUTION ===================== */

static void fill(pkt_t *p, uint8_t sensor_id, int32_t value) {
    const uint32_t v = (uint32_t)value;
    p->data[0] = sensor_id;
    p->data[1] = (uint8_t)(v >> 24);
    p->data[2] = (uint8_t)(v >> 16);
    p->data[3] = (uint8_t)(v >> 8);
    p->data[4] = (uint8_t)v;
    p->len = 5;
}

int send_reading(uint8_t sensor_id, int32_t value) {
    pkt_t *p = pkt_alloc();
    if (p == NULL) {
        return -1;
    }
    fill(p, sensor_id, value);
    if (radio_tx(p) < 0) {
        pkt_free(p); /* refused: still ours */
        return -2;
    }
    return 0; /* queued: the radio owns it now, so don't touch it */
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

static int check_mem(const void *got, const void *want, size_t n, int line) {
    const unsigned char *g = (const unsigned char *)got;
    const unsigned char *w = (const unsigned char *)want;
    for (size_t i = 0; i < n; i++) {
        if (g[i] != w[i]) {
            printf("      line %d: byte %zu is 0x%02X, expected 0x%02X\n", line, i, (unsigned)g[i],
                   (unsigned)w[i]);
            failures++;
            return 0;
        }
    }
    return 1;
}

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

/* ---- a pool of 4 packets that detects double frees and leaks ---- */
#define POOL 4u
static pkt_t g_pkt[POOL];
static bool g_used[POOL];
static unsigned g_double_frees;

pkt_t *pkt_alloc(void) {
    for (unsigned i = 0; i < POOL; i++) {
        if (!g_used[i]) {
            g_used[i] = true;
            memset(&g_pkt[i], 0, sizeof g_pkt[i]);
            return &g_pkt[i];
        }
    }
    return NULL;
}

void pkt_free(pkt_t *p) {
    const unsigned i = (unsigned)(p - g_pkt);
    if (!g_used[i]) {
        g_double_frees++;
        return;
    }
    g_used[i] = false;
}

static unsigned in_use(void) {
    unsigned n = 0;
    for (unsigned i = 0; i < POOL; i++) {
        n += g_used[i] ? 1u : 0u;
    }
    return n;
}

/* ---- a radio that queues packets and sends them later ---- */
static pkt_t *g_queue[8];
static unsigned g_queued;
static bool g_link_up = true;
static uint8_t g_sent[8][5];
static unsigned g_nsent;

int radio_tx(pkt_t *p) {
    if (!g_link_up || g_queued == 8u) {
        return -1;
    }
    g_queue[g_queued++] = p;
    return 0;
}

static void radio_transmit_all(void) { /* later, in the radio's own context */
    for (unsigned i = 0; i < g_queued; i++) {
        memcpy(g_sent[g_nsent++], g_queue[i]->data, 5);
        pkt_free(g_queue[i]);
    }
    g_queued = 0;
}

static void reset(void) {
    memset(g_used, 0, sizeof g_used);
    g_double_frees = 0;
    g_queued = 0;
    g_nsent = 0;
    g_link_up = true;
}

static void test_sent_packets_belong_to_the_radio(void) {
    reset();
    check_eq((uintmax_t)send_reading(1, 1000), 0, __LINE__);
    check_eq((uintmax_t)send_reading(2, -1), 0, __LINE__);
    radio_transmit_all();
    check_eq((uintmax_t)g_double_frees, 0u, __LINE__);
    check_eq((uintmax_t)in_use(), 0u, __LINE__);
    if (!check_eq((uintmax_t)g_nsent, 2u, __LINE__)) return;
    const uint8_t first[5] = {1, 0x00, 0x00, 0x03, 0xE8};
    const uint8_t second[5] = {2, 0xFF, 0xFF, 0xFF, 0xFF};
    check_mem(g_sent[0], first, 5, __LINE__);
    check_mem(g_sent[1], second, 5, __LINE__);
}

static void test_refused_packets_are_returned_to_the_pool(void) {
    reset();
    g_link_up = false;
    for (int i = 0; i < 10; i++) {
        check_eq((uintmax_t)send_reading(3, i), (uintmax_t)(-2), __LINE__);
    }
    check_eq((uintmax_t)in_use(), 0u, __LINE__); /* no leak */
    check_eq((uintmax_t)g_double_frees, 0u, __LINE__);
}

static void test_empty_pool(void) {
    reset();
    for (int i = 0; i < 4; i++) {
        /* all four packets queued, owned by the radio */
        check_eq((uintmax_t)send_reading(4, i), 0, __LINE__);
    }
    check_eq((uintmax_t)send_reading(4, 99), (uintmax_t)(-1), __LINE__);
    radio_transmit_all();
    check_eq((uintmax_t)in_use(), 0u, __LINE__);
}

int main(void) {
    run("sent packets belong to the radio", test_sent_packets_belong_to_the_radio);
    run("refused packets are returned to the pool", test_refused_packets_are_returned_to_the_pool);
    run("empty pool", test_empty_pool);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
