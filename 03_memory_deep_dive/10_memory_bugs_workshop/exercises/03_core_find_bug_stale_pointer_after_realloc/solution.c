/*
 * Solution 03 - Find the bug: the log that loses its lines
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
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

/* ===================== SOLUTION ===================== */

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
    memcpy(tb->data + tb->len, s, n + 1u); /* position computed after any move */
    tb->len += n;
    return true;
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
