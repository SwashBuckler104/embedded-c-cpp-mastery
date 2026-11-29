#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "api.h"
#include "emb/compiler.h"
#include "emb_test.h"

/* A realloc that always moves. Each block carries its size in a header. Under ASan the old block
 * is really freed (ASan quarantines it and reports any later access). Without ASan it's poisoned
 * and kept until the end of the test, with slack after it, so a stale write can't corrupt the real
 * heap. */
#ifdef EMB_HAVE_ASAN
#define SLACK 0u
#else
#define SLACK 256u
#endif
typedef struct {
    size_t size;
    max_align_t align_;
} hdr_t;
static hdr_t *g_quarantine[32];
static size_t g_nquarantine;

void *buf_realloc(void *p, size_t n) {
    hdr_t *h = malloc(sizeof(hdr_t) + n + SLACK);
    if (h == NULL) {
        return NULL;
    }
    h->size = n;
    if (p != NULL) {
        hdr_t *old = (hdr_t *)p - 1;
        memcpy(h + 1, p, old->size < n ? old->size : n);
        buf_free(p);
    }
    return h + 1;
}

void buf_free(void *p) {
    if (p == NULL) {
        return;
    }
    hdr_t *h = (hdr_t *)p - 1;
#ifdef EMB_HAVE_ASAN
    free(h);
#else
    memset(p, 0xEE, h->size);
    if (g_nquarantine < sizeof g_quarantine / sizeof g_quarantine[0]) {
        g_quarantine[g_nquarantine++] = h;
    } else {
        free(h);
    }
#endif
}

static void empty_quarantine(void) {
    for (size_t i = 0; i < g_nquarantine; i++) {
        free(g_quarantine[i]);
    }
    g_nquarantine = 0;
}

TEST(short_log_without_growth) {
    textbuf_t tb;
    REQUIRE(tb_init(&tb));
    REQUIRE(tb_append(&tb, "boot "));
    REQUIRE(tb_append(&tb, "ok"));
    CHECK_STR(tb.data, "boot ok");
    CHECK_EQ(tb.len, 7u);
    tb_free(&tb);
    empty_quarantine();
}

TEST(long_log_across_several_growths) {
    textbuf_t tb;
    REQUIRE(tb_init(&tb));
    char expected[512] = "";
    for (int i = 0; i < 20; i++) {
        const char *line = (i % 2) ? "imu ok;" : "gnss fix 3d;";
        REQUIRE(tb_append(&tb, line));
        strcat(expected, line);
    }
    CHECK_STR(tb.data, expected);
    CHECK_EQ(tb.len, strlen(expected));
    CHECK(tb.cap >= tb.len + 1u);
    tb_free(&tb);
    empty_quarantine();
}
