/*
 * Solution 05 - Find the bug: two calls, one static buffer
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* ===================== SOLUTION ===================== */

/* The caller provides the storage: reentrant and safe to call twice in one expression. */
static void fmt_hex8(uint8_t v, char buf[5]) { snprintf(buf, 5, "0x%02X", (unsigned)v); }

void fmt_pair(uint8_t a, uint8_t b, char *out, size_t out_size) {
    char ha[5];
    char hb[5];
    fmt_hex8(a, ha);
    fmt_hex8(b, hb);
    snprintf(out, out_size, "%s-%s", ha, hb);
}

/* ============ CHECKS (same as exercise.c) ============ */

static int failures = 0;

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

static void test_two_different_values(void) {
    char out[16];
    fmt_pair(0x12, 0xAB, out, sizeof out);
    check_str(out, "0x12-0xAB", __LINE__);
    fmt_pair(0xAB, 0x12, out, sizeof out);
    check_str(out, "0xAB-0x12", __LINE__);
}

static void test_edges_and_truncation(void) {
    char out[16];
    fmt_pair(0x00, 0xFF, out, sizeof out);
    check_str(out, "0x00-0xFF", __LINE__);
    char small[6];
    fmt_pair(0x01, 0x02, small, sizeof small);
    check_str(small, "0x01-", __LINE__);
}

int main(void) {
    run("two different values", test_two_different_values);
    run("edges and truncation", test_edges_and_truncation);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
