/*
 * Solution 03 - A bounded string builder for log lines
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

typedef struct {
    char *buf;
    size_t cap;
    size_t len;
    bool truncated;
} strbuf_t;

/* ===================== SOLUTION ===================== */

void sb_init(strbuf_t *sb, char *buf, size_t cap) {
    sb->buf = buf;
    sb->cap = cap;
    sb->len = 0;
    sb->truncated = false;
    buf[0] = '\0';
}

static void append_n(strbuf_t *sb, const char *s, size_t n) {
    size_t room = sb->cap - 1u - sb->len; /* len <= cap - 1 always holds */
    size_t take = n <= room ? n : room;
    memcpy(sb->buf + sb->len, s, take);
    sb->len += take;
    sb->buf[sb->len] = '\0';
    if (take < n) {
        sb->truncated = true;
    }
}

void sb_append(strbuf_t *sb, const char *s) { append_n(sb, s, strlen(s)); }

void sb_append_char(strbuf_t *sb, char c) { append_n(sb, &c, 1); }

void sb_append_u32(strbuf_t *sb, uint32_t v) {
    char tmp[11]; /* "4294967295" + '\0' */
    char *p = tmp + sizeof tmp;
    *--p = '\0';
    do {
        *--p = (char)('0' + v % 10u);
        v /= 10u;
    } while (v != 0u);
    sb_append(sb, p);
}

void sb_append_hex8(strbuf_t *sb, uint8_t v) {
    static const char digits[] = "0123456789ABCDEF";
    char hex[2] = {digits[v >> 4], digits[v & 0x0Fu]};
    append_n(sb, hex, 2);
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

/* Exact-size heap storage, so ASan catches a write one past the end. */
static char *storage(size_t cap) {
    char *p = malloc(cap);
    if (p == NULL) {
        abort();
    }
    memset(p, 'X', cap);
    return p;
}

static void test_builds_a_log_line(void) {
    char *mem = storage(64);
    strbuf_t sb;
    sb_init(&sb, mem, 64);
    sb_append(&sb, "t=");
    sb_append_u32(&sb, 4000000000u);
    sb_append(&sb, " id=0x");
    sb_append_hex8(&sb, 0x3A);
    sb_append_char(&sb, ' ');
    sb_append_u32(&sb, 0);
    check_str(mem, "t=4000000000 id=0x3A 0", __LINE__);
    check_eq((uintmax_t)sb.len, (uintmax_t)strlen(mem), __LINE__);
    check(!sb.truncated, __LINE__);
    free(mem);
}

static void test_truncates_and_stays_terminated(void) {
    char *mem = storage(8);
    strbuf_t sb;
    sb_init(&sb, mem, 8);
    sb_append(&sb, "abc");
    sb_append(&sb, "defghij");
    check_str(mem, "abcdefg", __LINE__);
    check_eq((uintmax_t)sb.len, 7, __LINE__);
    check(sb.truncated, __LINE__);
    sb_append_char(&sb, 'Z'); /* full: nothing more fits, flag stays set */
    sb_append_u32(&sb, 99);
    check_str(mem, "abcdefg", __LINE__);
    check(sb.truncated, __LINE__);
    free(mem);
}

static void test_partial_number_and_hex(void) {
    char *mem = storage(6);
    strbuf_t sb;
    sb_init(&sb, mem, 6);
    sb_append(&sb, "n=");
    sb_append_u32(&sb, 123456); /* only "123" fits */
    check_str(mem, "n=123", __LINE__);
    check(sb.truncated, __LINE__);
    free(mem);

    mem = storage(4);
    sb_init(&sb, mem, 4);
    sb_append(&sb, "ab");
    sb_append_hex8(&sb, 0xFF); /* one of two digits fits */
    check_str(mem, "abF", __LINE__);
    check(sb.truncated, __LINE__);
    free(mem);
}

static void test_capacity_one_holds_only_the_terminator(void) {
    char *mem = storage(1);
    strbuf_t sb;
    sb_init(&sb, mem, 1);
    check_str(mem, "", __LINE__);
    sb_append(&sb, "x");
    check_str(mem, "", __LINE__);
    check_eq((uintmax_t)sb.len, 0, __LINE__);
    check(sb.truncated, __LINE__);
    free(mem);
}

static void test_appending_empty_is_not_truncation(void) {
    char *mem = storage(3);
    strbuf_t sb;
    sb_init(&sb, mem, 3);
    sb_append(&sb, "ab");
    sb_append(&sb, "");
    check(!sb.truncated, __LINE__);
    check_str(mem, "ab", __LINE__);
    free(mem);
}

int main(void) {
    run("builds a log line", test_builds_a_log_line);
    run("truncates and stays terminated", test_truncates_and_stays_terminated);
    run("partial number and hex", test_partial_number_and_hex);
    run("capacity one holds only the terminator", test_capacity_one_holds_only_the_terminator);
    run("appending empty is not truncation", test_appending_empty_is_not_truncation);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
