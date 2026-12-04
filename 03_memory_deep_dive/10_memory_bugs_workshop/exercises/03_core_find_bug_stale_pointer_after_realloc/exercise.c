/*
 * Exercise 03 - core (15 min) - Find the bug: the log that loses its lines
 *
 * A growable text buffer collects log lines for upload. Short logs are fine. Long ones lose
 * text at exactly the points where the buffer grew.
 *
 *     typedef struct { char *data; size_t len, cap; } textbuf_t;
 *
 *     bool tb_init(textbuf_t *tb);                 // 16 bytes to start, empty string
 *     bool tb_append(textbuf_t *tb, const char *s); // grows by doubling; data stays NUL-terminated
 *     void tb_free(textbuf_t *tb);
 *
 *     // provided by the platform (the checks): like realloc and free
 *     void *buf_realloc(void *p, size_t n);
 *     void buf_free(void *p);
 *
 * The checks' buf_realloc always moves the block, as a real allocator does whenever it can't
 * grow in place. Find the bug in exercise.c. Under asan-ubsan you also get AddressSanitizer's
 * report, with the stacks of the bad access, the free and the allocation.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* HAVE_ASAN is 1 when AddressSanitizer is compiled in. */
#if defined(__SANITIZE_ADDRESS__)
#define HAVE_ASAN 1
#elif defined(__has_feature)
#if __has_feature(address_sanitizer)
#define HAVE_ASAN 1
#endif
#endif

typedef struct {
    char *data;
    size_t len, cap;
} textbuf_t;

void *buf_realloc(void *p, size_t n);
void buf_free(void *p);

/* ===================== YOUR CODE ===================== */

bool tb_init(textbuf_t *tb) {
    tb->data = buf_realloc(NULL, 16);
    if (tb->data == NULL) {
        return false;
    }
    tb->data[0] = '\0';
    tb->len = 0;
    tb->cap = 16;
    return true;
}

void tb_free(textbuf_t *tb) {
    buf_free(tb->data);
    tb->data = NULL;
    tb->len = tb->cap = 0;
}

bool tb_append(textbuf_t *tb, const char *s) {
    const size_t n = strlen(s);
    char *end = tb->data + tb->len; /* where the new text goes */
    if (tb->len + n + 1u > tb->cap) {
        size_t cap = tb->cap;
        while (tb->len + n + 1u > cap) {
            cap *= 2u;
        }
        char *bigger = buf_realloc(tb->data, cap);
        if (bigger == NULL) {
            return false;
        }
        tb->data = bigger;
        tb->cap = cap;
    }
    memcpy(end, s, n + 1u);
    tb->len += n;
    return true;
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

static int check_str(const char *got, const char *want, int line) {
    if (got == NULL || want == NULL || strcmp(got, want) != 0) {
        printf("      line %d: got \"%s\", expected \"%s\"\n", line, got ? got : "(null)",
               want ? want : "(null)");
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

/* A realloc that always moves. Each block carries its size in a header. Under ASan the old block
 * is really freed (ASan quarantines it and reports any later access). Without ASan it's poisoned
 * and kept until the end of the checks, with slack after it, so a stale write can't corrupt the
 * real
 * heap. */
#ifdef HAVE_ASAN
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
#ifdef HAVE_ASAN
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

static void test_short_log_without_growth(void) {
    textbuf_t tb;
    if (!check(tb_init(&tb), __LINE__)) return;
    if (!check(tb_append(&tb, "boot "), __LINE__)) return;
    if (!check(tb_append(&tb, "ok"), __LINE__)) return;
    check_str(tb.data, "boot ok", __LINE__);
    check_eq((uintmax_t)tb.len, 7u, __LINE__);
    tb_free(&tb);
    empty_quarantine();
}

static void test_long_log_across_several_growths(void) {
    textbuf_t tb;
    if (!check(tb_init(&tb), __LINE__)) return;
    char expected[512] = "";
    for (int i = 0; i < 20; i++) {
        const char *line = (i % 2) ? "imu ok;" : "gnss fix 3d;";
        if (!check(tb_append(&tb, line), __LINE__)) return;
        strcat(expected, line);
    }
    check_str(tb.data, expected, __LINE__);
    check_eq((uintmax_t)tb.len, (uintmax_t)strlen(expected), __LINE__);
    check(tb.cap >= tb.len + 1u, __LINE__);
    tb_free(&tb);
    empty_quarantine();
}

int main(void) {
    run("short log without growth", test_short_log_without_growth);
    run("long log across several growths", test_long_log_across_several_growths);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Which pointer is computed before the buffer might move, and used after?
 *
 * 2. Any pointer into a block is invalidated by realloc, whether or not the block moved this time.
 *    Compute positions after growing, or keep offsets (tb->len) instead of pointers.
 */
