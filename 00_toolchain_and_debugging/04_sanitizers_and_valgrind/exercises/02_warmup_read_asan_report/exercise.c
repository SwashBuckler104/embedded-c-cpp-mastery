/*
 * Exercise 02 - warm-up (10 min) - Read an AddressSanitizer report
 *
 * Sanitizer reports look intimidating, but they're very regular. Here is a real report from GCC
 * 11 for the program below, built with gcc -g -O0 -fsanitize=address frames.c (paths
 * shortened):
 *
 *      1  #include <stdint.h>
 *      2  #include <stdlib.h>
 *      3  #include <string.h>
 *      4
 *      5  typedef struct { uint16_t id; uint8_t len; uint8_t data[8]; } frame_t;
 *      6
 *      7  static frame_t *frame_new(uint16_t id) {
 *      8      frame_t *f = malloc(sizeof *f);
 *      9      f->id = id;
 *     10      f->len = 0;
 *     11      return f;
 *     12  }
 *     13
 *     14  static void frame_append(frame_t *f, const uint8_t *src, size_t n) {
 *     15      memcpy(f->data + f->len, src, n);
 *     16      f->len = (uint8_t)(f->len + n);
 *     17  }
 *     18
 *     19  int main(void) {
 *     20      const uint8_t chunk[6] = {1, 2, 3, 4, 5, 6};
 *     21      frame_t *f = frame_new(0x123);
 *     22      frame_append(f, chunk, 6);
 *     23      frame_append(f, chunk, 6);
 *     24      free(f);
 *     25      return 0;
 *     26  }
 *
 *     ==PID==ERROR: AddressSanitizer: heap-buffer-overflow on address 0x50200000001c at pc 0x7ffff743a2c3 ...
 *     WRITE of size 6 at 0x50200000001c thread T0
 *         #0 0x7ffff743a2c2 in __interceptor_memcpy .../sanitizer_common_interceptors.inc:827
 *         #1 0x5555555553aa in frame_append frames.c:15
 *         #2 0x555555555503 in main frames.c:23
 *         ...
 *     0x50200000001c is located 0 bytes to the right of 12-byte region [0x502000000010,0x50200000001c)
 *     allocated by thread T0 here:
 *         #0 0x7ffff74b4887 in __interceptor_malloc .../asan_malloc_linux.cpp:145
 *         #1 0x5555555552a4 in frame_new frames.c:8
 *         #2 0x5555555554c6 in main frames.c:21
 *
 *     SUMMARY: AddressSanitizer: heap-buffer-overflow ... in __interceptor_memcpy
 *     Shadow bytes around the buggy address:
 *     =>0x0a047fff8000: fa fa 00[04]fa fa fa fa fa fa fa fa fa fa fa fa
 *     Shadow byte legend (one shadow byte represents 8 application bytes):
 *       Addressable: 00   Partially addressable: 01 02 03 04 05 06 07   Heap left redzone: fa
 *
 * Find, from the report above:
 *
 *   1. kind: the error kind after "AddressSanitizer:"
 *   2. access: read or write
 *   3. size: bytes in the faulting access
 *   4. function: your function containing the faulting line, not the interceptor
 *   5. line: its line number
 *   6. caller_line: the line in main that made the call
 *   7. region: size of the allocated block in bytes
 *   8. offset: how many bytes into the block the first invalid byte is
 *   9. shadow: how many of the 8 bytes in the faulting granule are addressable
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   Fill in the answers[] array below, then build and run. Each answer prints
 *   PASS or FAIL. solution.c has the answers with explanations.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== YOUR ANSWERS ===================== */

static const char *const answers[] = {
    "?", /* kind */
    "?", /* access */
    "?", /* size */
    "?", /* function */
    "?", /* line */
    "?", /* caller_line */
    "?", /* region */
    "?", /* offset */
    "?", /* shadow */
};

/* ============ CHECKS (no need to edit below) ============ */

static const uint32_t answer_hashes[] = {
    0x7068593Du,
    0xBE269F5Cu,
    0x330CA589u,
    0x8CA4391Bu,
    0x18EB258Bu,
    0x8EF29B12u,
    0x1DEB2D6Au,
    0x1DEB2D6Au,
    0x310CA263u,
};

static int failures = 0;

/* Answers are compared by hash (FNV-1a of the lower-cased, trimmed text),
 * so this file does not give them away. */
static uint32_t answer_hash(const char *s) {
    uint32_t h = 2166136261u;
    int pending_space = 0;
    while (*s == ' ' || *s == '\t') {
        s++;
    }
    for (; *s != '\0'; s++) {
        if (*s == ' ' || *s == '\t') {
            pending_space = 1;
            continue;
        }
        if (pending_space) {
            h = (h ^ (uint32_t)' ') * 16777619u;
            pending_space = 0;
        }
        h = (h ^ (uint32_t)(unsigned char)tolower((unsigned char)*s)) * 16777619u;
    }
    return h;
}

static void check_answers(void) {
    const size_t n = sizeof answers / sizeof answers[0];
    for (size_t i = 0; i < n; i++) {
        const int ok = answer_hash(answers[i]) == answer_hashes[i];
        printf("%s  answer %zu: \"%s\"\n", ok ? "PASS" : "FAIL", i + 1, answers[i]);
        if (!ok) {
            failures++;
        }
    }
}

static void test_read_asan_report(void) { check_answers(); }

int main(void) {
    test_read_asan_report();

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Frame #0 is often inside the sanitizer's interceptor for a libc function (memcpy). The first
 *    frame in your code is the line to fix.
 *
 * 2. frame_t is 2 + 1 + 8 = 11 bytes, plus 1 byte of tail padding for uint16_t alignment: 12. The
 *    second append writes bytes 9 to 14 of a 12-byte block.
 *
 * 3. ASan's shadow memory has one byte per 8 application bytes. 00 means all 8 are addressable, 04
 *    means only the first 4, and fa is a redzone. The faulting granule is the one in brackets.
 */
