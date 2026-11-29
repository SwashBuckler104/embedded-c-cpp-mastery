#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "api.h"
#include "emb_test.h"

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

TEST(sent_packets_belong_to_the_radio) {
    reset();
    CHECK_EQ(send_reading(1, 1000), 0);
    CHECK_EQ(send_reading(2, -1), 0);
    radio_transmit_all();
    CHECK_EQ(g_double_frees, 0u);
    CHECK_EQ(in_use(), 0u);
    REQUIRE_EQ(g_nsent, 2u);
    const uint8_t first[5] = {1, 0x00, 0x00, 0x03, 0xE8};
    const uint8_t second[5] = {2, 0xFF, 0xFF, 0xFF, 0xFF};
    CHECK_MEM(g_sent[0], first, 5);
    CHECK_MEM(g_sent[1], second, 5);
}

TEST(refused_packets_are_returned_to_the_pool) {
    reset();
    g_link_up = false;
    for (int i = 0; i < 10; i++) {
        CHECK_EQ(send_reading(3, i), -2);
    }
    CHECK_EQ(in_use(), 0u); /* no leak */
    CHECK_EQ(g_double_frees, 0u);
}

TEST(empty_pool) {
    reset();
    for (int i = 0; i < 4; i++) {
        CHECK_EQ(send_reading(4, i), 0); /* all four packets queued, owned by the radio */
    }
    CHECK_EQ(send_reading(4, 99), -1);
    radio_transmit_all();
    CHECK_EQ(in_use(), 0u);
}
