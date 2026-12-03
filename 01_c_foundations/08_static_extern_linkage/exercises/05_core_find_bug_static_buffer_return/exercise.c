/*
 * Exercise 05 - core (10 min) - Find the bug: two calls, one static buffer
 *
 * fmt_pair(0x12, 0xAB, out, n) should produce "0x12-0xAB", but it produces "0x12-0x12" or
 * "0xAB-0xAB" depending on the compiler. Fix exercise.c. The helper fmt_hex8 is private to the
 * file, so you may change its signature.
 *
 *     // Writes "0xAA-0xBB" (upper-case hex) into out; always NUL-terminates when out_size > 0.
 *     void fmt_pair(uint8_t a, uint8_t b, char *out, size_t out_size);
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* ===================== YOUR CODE ===================== */

/* Returns "0xNN" for v. */
static const char *fmt_hex8(uint8_t v) {
    static char buf[5];
    snprintf(buf, sizeof buf, "0x%02X", (unsigned)v);
    return buf;
}

void fmt_pair(uint8_t a, uint8_t b, char *out, size_t out_size) {
    snprintf(out, out_size, "%s-%s", fmt_hex8(a), fmt_hex8(b));
}

/* ============ CHECKS (no need to edit below) ============ */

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

/*
 * HINTS (read one at a time)
 *
 * 1. What does fmt_hex8 return? Where does that memory live, and how many of it are there?
 *
 * 2. Both arguments to snprintf are evaluated before it runs, and they point at the same static
 *    buffer. Whichever call ran last wins. The order of argument evaluation is unspecified, which
 *    is why compilers disagree.
 *
 * 3. Make the caller own the memory: static void fmt_hex8(uint8_t v, char buf[5]). Or format both
 *    values in one snprintf with "0x%02X-0x%02X".
 *
 * FOLLOW-UP QUESTIONS
 *   - Name standard library functions with this design (strtok, asctime, inet_ntoa). What are
 *     their reentrant replacements?
 *   - Why is this pattern also unsafe when an ISR or a second RTOS task calls the same function?
 */
