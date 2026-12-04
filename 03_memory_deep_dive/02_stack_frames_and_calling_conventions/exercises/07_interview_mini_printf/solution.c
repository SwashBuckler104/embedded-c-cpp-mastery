/*
 * Solution 07 - A minimal `snprintf` for a small target
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <limits.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* ===================== SOLUTION ===================== */

typedef struct {
    char *buf;
    size_t cap;
    size_t len; /* characters produced, including any that didn't fit */
} out_t;

static void put(out_t *o, char c) {
    if (o->len + 1u < o->cap) {
        o->buf[o->len] = c;
    }
    o->len++;
}

static void put_str(out_t *o, const char *s) {
    for (; *s != '\0'; s++) {
        put(o, *s);
    }
}

static void put_uint(out_t *o, unsigned v, unsigned base, bool upper, bool negative, bool zero_pad,
                     unsigned width) {
    const char *digits = upper ? "0123456789ABCDEF" : "0123456789abcdef";
    char tmp[12];
    unsigned n = 0;
    do {
        tmp[n++] = digits[v % base];
        v /= base;
    } while (v != 0u);
    const unsigned body = n + (negative ? 1u : 0u);
    const unsigned pad = width > body ? width - body : 0u;
    if (!zero_pad) {
        for (unsigned i = 0; i < pad; i++) {
            put(o, ' ');
        }
    }
    if (negative) {
        put(o, '-');
    }
    if (zero_pad) {
        for (unsigned i = 0; i < pad; i++) {
            put(o, '0');
        }
    }
    while (n > 0u) {
        put(o, tmp[--n]);
    }
}

int mini_vsnprintf(char *buf, size_t cap, const char *fmt, va_list ap) {
    out_t o = {buf, cap, 0};
    for (const char *p = fmt; *p != '\0'; p++) {
        if (*p != '%') {
            put(&o, *p);
            continue;
        }
        const char *start = p++;
        bool zero_pad = false;
        unsigned width = 0;
        if (*p == '0') {
            zero_pad = true;
            p++;
        }
        while (*p >= '0' && *p <= '9' && width < 64u) {
            width = width * 10u + (unsigned)(*p - '0');
            p++;
        }
        switch (*p) {
        case 'd':
        case 'i': {
            const int v = va_arg(ap, int);
            const unsigned mag = v < 0 ? 0u - (unsigned)v : (unsigned)v;
            put_uint(&o, mag, 10, false, v < 0, zero_pad, width);
            break;
        }
        case 'u':
            put_uint(&o, va_arg(ap, unsigned), 10, false, false, zero_pad, width);
            break;
        case 'x':
        case 'X':
            put_uint(&o, va_arg(ap, unsigned), 16, *p == 'X', false, zero_pad, width);
            break;
        case 'c':
            put(&o, (char)va_arg(ap, int)); /* char arrives promoted to int */
            break;
        case 's': {
            const char *s = va_arg(ap, const char *);
            put_str(&o, s != NULL ? s : "(null)");
            break;
        }
        case '%':
            put(&o, '%');
            break;
        default: /* unsupported: copy the sequence literally */
            for (const char *q = start; q < p; q++) {
                put(&o, *q);
            }
            if (*p == '\0') {
                p--; /* let the loop see the terminator */
            } else {
                put(&o, *p);
            }
            break;
        }
    }
    if (cap > 0u) {
        buf[o.len < cap ? o.len : cap - 1u] = '\0';
    }
    return (int)o.len;
}

int mini_snprintf(char *buf, size_t cap, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    const int n = mini_vsnprintf(buf, cap, fmt, ap);
    va_end(ap);
    return n;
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

/* Compare against the C library for everything both support. */
#define SAME(...)                                                    \
    do {                                                             \
        char mine[64], libc[64];                                     \
        const int a = mini_snprintf(mine, sizeof mine, __VA_ARGS__); \
        const int b = snprintf(libc, sizeof libc, __VA_ARGS__);      \
        check_eq((uintmax_t)a, (uintmax_t)b, __LINE__);              \
        check_str(mine, libc, __LINE__);                             \
    } while (0)

static void test_conversions_match_the_library(void) {
    SAME("plain text");
    SAME("%d %i %u", 42, -7, 4000000000u);
    SAME("%d|%d", INT_MIN, INT_MAX);
    SAME("%x %X %x", 0xBEEFu, 0xbeefu, 0u);
    SAME("%c%c%c", 'a', 'B', '9');
    SAME("[%s] [%s]", "motor", "");
    SAME("100%%");
    SAME("%08x|%5d|%02u|%05d|%3d", 0x1234u, 42, 7u, -42, -1234);
    SAME("%0d|%1d|%4x", 5, 0, 0xABCDEu);
    SAME("t=%u.%03u s", 12u, 5u);
}

static int call_v(char *buf, size_t cap, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    const int n = mini_vsnprintf(buf, cap, fmt, ap);
    va_end(ap);
    return n;
}

/* call_v has no format attribute, so these deliberately odd formats compile without -Wformat
 * errors; the attributed mini_snprintf would (rightly) reject them at compile time. */
static void test_null_string_and_unknown_sequences(void) {
    char buf[32];
    check_eq((uintmax_t)call_v(buf, sizeof buf, "[%s]", (const char *)NULL), 8, __LINE__);
    check_str(buf, "[(null)]", __LINE__);
    check_eq((uintmax_t)call_v(buf, sizeof buf, "a%qb%"), 5, __LINE__);
    check_str(buf, "a%qb%", __LINE__);
    check_eq((uintmax_t)call_v(buf, sizeof buf, "%5q"), 3, __LINE__);
    check_str(buf, "%5q", __LINE__);
}

static void test_truncation(void) {
    char buf[8];
    memset(buf, '#', sizeof buf);
    check_eq((uintmax_t)mini_snprintf(buf, sizeof buf, "speed=%d rpm", 12345), 15, __LINE__);
    check_str(buf, "speed=1", __LINE__);
    check_eq((uintmax_t)mini_snprintf(buf, 1, "abc"), 3, __LINE__);
    check_str(buf, "", __LINE__);
    buf[0] = 'Z';
    check_eq((uintmax_t)mini_snprintf(buf, 0, "abc%d", 1), 4, __LINE__);
    check_eq((uintmax_t)buf[0], 'Z', __LINE__); /* cap 0: nothing written at all */
}

int main(void) {
    run("conversions match the library", test_conversions_match_the_library);
    run("null string and unknown sequences", test_null_string_and_unknown_sequences);
    run("truncation", test_truncation);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
