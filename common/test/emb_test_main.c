/*
 * emb_test_main.c - registry, check implementations and main() for emb_test.h.
 * Fixed-size registry, no heap.
 */
#include "emb_test.h"

#include <ctype.h>
#include <inttypes.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define EMB_MAX_TESTS 256

/* Sanitizer defaults baked into every test binary, so running one directly
 * (without CTest's environment) behaves the same as under CTest. The
 * ASAN_OPTIONS/UBSAN_OPTIONS environment variables still override these. */
#if defined(__SANITIZE_ADDRESS__)
#define EMB_HAVE_ASAN 1
#elif defined(__has_feature)
#if __has_feature(address_sanitizer)
#define EMB_HAVE_ASAN 1
#endif
#endif
#ifdef EMB_HAVE_ASAN
const char *__asan_default_options(void);
__attribute__((used)) const char *__asan_default_options(void) {
    return "detect_stack_use_after_return=1:strict_string_checks=1:detect_leaks=1";
}
const char *__ubsan_default_options(void);
__attribute__((used)) const char *__ubsan_default_options(void) {
    return "print_stacktrace=1:halt_on_error=1";
}
#endif

typedef struct {
    const char *name;
    emb_test_fn fn;
} emb_test_entry;

static emb_test_entry s_tests[EMB_MAX_TESTS];
static size_t s_test_count;
static int s_failures;
static const char *s_current = "?";

void emb_test_register(const char *name, emb_test_fn fn) {
    if (s_test_count >= EMB_MAX_TESTS) {
        fprintf(stderr, "emb_test: too many tests (max %d)\n", EMB_MAX_TESTS);
        abort();
    }
    s_tests[s_test_count].name = name;
    s_tests[s_test_count].fn = fn;
    s_test_count++;
}

int emb_test_failures(void) { return s_failures; }

static void fail_header(const char *file, int line) {
    const char *base = strrchr(file, '/');
    printf("  [FAIL] %s  (%s:%d)\n", s_current, base ? base + 1 : file, line);
}

int emb_check(int ok, const char *expr, const char *file, int line) {
    if (!ok) {
        fail_header(file, line);
        printf("         CHECK(%s)\n", expr);
        s_failures++;
    }
    return ok;
}

int emb_check_eq_u(uintmax_t a, uintmax_t b, const char *ea, const char *eb, const char *file,
                   int line) {
    if (a != b) {
        fail_header(file, line);
        printf("         CHECK_EQ(%s, %s)\n", ea, eb);
        printf("         left : %" PRIdMAX " (0x%" PRIXMAX ")\n", (intmax_t)a, a);
        printf("         right: %" PRIdMAX " (0x%" PRIXMAX ")\n", (intmax_t)b, b);
        s_failures++;
        return 0;
    }
    return 1;
}

int emb_check_eq_ptr(const void *a, const void *b, const char *ea, const char *eb,
                     const char *file, int line) {
    if (a != b) {
        fail_header(file, line);
        printf("         CHECK_EQ_PTR(%s, %s)\n         left : %p\n         right: %p\n", ea, eb,
               a, b);
        s_failures++;
        return 0;
    }
    return 1;
}

int emb_check_str(const char *a, const char *b, const char *ea, const char *eb, const char *file,
                  int line) {
    const int ok = (a != NULL && b != NULL) ? (strcmp(a, b) == 0) : (a == b);
    if (!ok) {
        fail_header(file, line);
        printf("         CHECK_STR(%s, %s)\n", ea, eb);
        printf("         left : %s%s%s\n", a ? "\"" : "", a ? a : "NULL", a ? "\"" : "");
        printf("         right: %s%s%s\n", b ? "\"" : "", b ? b : "NULL", b ? "\"" : "");
        s_failures++;
    }
    return ok;
}

int emb_check_mem(const void *a, const void *b, size_t n, const char *ea, const char *eb,
                  const char *file, int line) {
    const unsigned char *pa = (const unsigned char *)a;
    const unsigned char *pb = (const unsigned char *)b;
    for (size_t i = 0; i < n; i++) {
        if (pa[i] != pb[i]) {
            fail_header(file, line);
            printf("         CHECK_MEM(%s, %s, %zu)\n", ea, eb, n);
            printf("         first difference at byte %zu: 0x%02X vs 0x%02X\n", i, pa[i], pb[i]);
            s_failures++;
            return 0;
        }
    }
    return 1;
}

int emb_check_near(double a, double b, double tol, const char *ea, const char *eb,
                   const char *file, int line) {
    const int ok = fabs(a - b) <= tol;
    if (!ok) {
        fail_header(file, line);
        printf("         CHECK_NEAR(%s, %s, %g)\n         left : %.9g\n         right: %.9g\n",
               ea, eb, tol, a, b);
        s_failures++;
    }
    return ok;
}

/* ---------------------------------------------------------------- answers */

long emb_read_answer_file(const char *path, char *buf, size_t buf_size) {
    FILE *f = fopen(path, "rb");
    if (f == NULL || buf_size == 0) {
        if (f != NULL) {
            fclose(f);
        }
        return -1;
    }
    const size_t n = fread(buf, 1, buf_size - 1, f);
    fclose(f);
    buf[n] = '\0';
    return (long)n;
}

/* Copies the next meaningful line of `*cursor` into out (trimmed). Skips
 * blank lines and '#' comments. Returns 0 when the input is exhausted. */
static int next_line(const char **cursor, char *out, size_t out_size) {
    const char *p = *cursor;
    while (*p != '\0') {
        const char *start = p;
        while (*p != '\0' && *p != '\n') {
            p++;
        }
        const char *end = p;
        if (*p == '\n') {
            p++;
        }
        while (start < end && isspace((unsigned char)*start)) {
            start++;
        }
        while (end > start && isspace((unsigned char)end[-1])) {
            end--;
        }
        if (start == end || *start == '#') {
            continue;
        }
        size_t len = (size_t)(end - start);
        if (len >= out_size) {
            len = out_size - 1;
        }
        memcpy(out, start, len);
        out[len] = '\0';
        *cursor = p;
        return 1;
    }
    *cursor = p;
    return 0;
}

int emb_check_answer_text(const char *path, const char *expected, const char *file, int line) {
    static char buf[16384];
    char got[512];
    char want[512];
    if (emb_read_answer_file(path, buf, sizeof buf) < 0) {
        fail_header(file, line);
        printf("         cannot read answer file %s\n", path);
        s_failures++;
        return 0;
    }
    const char *g = buf;
    const char *w = expected;
    int lineno = 1;
    int ok = 1;
    for (;;) {
        const int hg = next_line(&g, got, sizeof got);
        const int hw = next_line(&w, want, sizeof want);
        if (!hg && !hw) {
            break;
        }
        if (!hg || !hw || strcmp(got, want) != 0) {
            if (ok) {
                fail_header(file, line);
                printf("         answer file: %s\n", path);
            }
            printf("         line %d: you wrote \"%s\", the program prints \"%s\"\n", lineno,
                   hg ? got : "<missing>", hw ? want : "<nothing more>");
            ok = 0;
        }
        lineno++;
    }
    if (!ok) {
        s_failures++;
    }
    return ok;
}

uint32_t emb_fnv1a(const char *s) {
    uint32_t h = 2166136261u;
    for (; *s != '\0'; s++) {
        h ^= (uint32_t)(unsigned char)*s;
        h *= 16777619u;
    }
    return h;
}

/* Lower-case and collapse runs of whitespace to one space. */
static void normalise(char *s) {
    char *w = s;
    int in_space = 0;
    for (char *r = s; *r != '\0'; r++) {
        if (isspace((unsigned char)*r)) {
            in_space = 1;
            continue;
        }
        if (in_space && w != s) {
            *w++ = ' ';
        }
        in_space = 0;
        *w++ = (char)tolower((unsigned char)*r);
    }
    *w = '\0';
}

int emb_check_answer_hashes(const char *path, const uint32_t *hashes, size_t count,
                            const char *file, int line) {
    static char buf[16384];
    char got[512];
    if (emb_read_answer_file(path, buf, sizeof buf) < 0) {
        fail_header(file, line);
        printf("         cannot read answer file %s\n", path);
        s_failures++;
        return 0;
    }
    const char *g = buf;
    size_t i = 0;
    int wrong = 0;
    while (next_line(&g, got, sizeof got)) {
        normalise(got);
        if (i < count && emb_fnv1a(got) != hashes[i]) {
            printf("         answer %zu (\"%s\") is not right yet\n", i + 1, got);
            wrong++;
        }
        i++;
    }
    if (i != count) {
        printf("         expected %zu answer lines, found %zu\n", count, i);
        wrong++;
    }
    if (wrong != 0) {
        fail_header(file, line);
        printf("         %d problem(s) in %s\n", wrong, path);
        s_failures++;
        return 0;
    }
    return 1;
}

/* ------------------------------------------------------------------- main */

int main(int argc, char **argv) {
    const char *filter = (argc > 1) ? argv[1] : NULL;
    size_t ran = 0;
    for (size_t i = 0; i < s_test_count; i++) {
        if (filter != NULL && strstr(s_tests[i].name, filter) == NULL) {
            continue;
        }
        s_current = s_tests[i].name;
        const int before = s_failures;
        s_tests[i].fn();
        printf("[%s] %s\n", (s_failures == before) ? " OK " : "FAIL", s_tests[i].name);
        fflush(stdout);
        ran++;
    }
    if (ran == 0) {
        printf("no tests ran (filter: %s)\n", filter ? filter : "<none>");
        return EXIT_FAILURE;
    }
    printf("%zu test(s), %d failed check(s)\n", ran, s_failures);
    return (s_failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
