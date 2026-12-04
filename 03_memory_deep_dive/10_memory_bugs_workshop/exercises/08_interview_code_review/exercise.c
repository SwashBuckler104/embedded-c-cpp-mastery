/*
 * Exercise 08 - interview (15 min) - Code review: find every memory bug
 *
 * An interviewer hands you this module and asks for every memory bug. There are five. For each,
 * give the line where the invalid access happens or the wrong size is computed.
 *
 *      1  #define NAME_LEN 8
 *      2  typedef struct { char name[NAME_LEN]; uint8_t *payload; size_t len; } record_t;
 *      3
 *      4  record_t *record_new(const char *name, const uint8_t *data, size_t len) {
 *      5      record_t *r = malloc(sizeof(record_t *));
 *      6      if (r == NULL) return NULL;
 *      7      strcpy(r->name, name);
 *      8      r->payload = malloc(len);
 *      9      memcpy(r->payload, data, len);
 *     10      r->len = len;
 *     11      return r;
 *     12  }
 *     13
 *     14  void record_free(record_t *r) {
 *     15      free(r);
 *     16      free(r->payload);
 *     17  }
 *     18
 *     19  uint8_t record_last(const record_t *r) {
 *     20      return r->payload[r->len];
 *     21  }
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
    "?", /* item 1 */
    "?", /* item 2 */
    "?", /* item 3 */
    "?", /* item 4 */
    "?", /* item 5 */
};

/* ============ CHECKS (no need to edit below) ============ */

static const uint32_t answer_hashes[] = {
    0x300CA0D0u,
    0x320CA3F6u,
    0x3C0CB3B4u,
    0x19EB271Eu,
    0x8DF2997Fu,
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

static void test_code_review(void) { check_answers(); }

int main(void) {
    test_code_review();

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Check every allocation's size, every copy's destination size, every allocation's result, the
 *    order of the frees, and every index.
 *
 * 2. Fixes: malloc(sizeof *r); a bounded copy that always terminates (and a decision about long
 *    names); check the payload allocation (and free r if it fails); free r->payload before r;
 *    r->payload[r->len - 1] with a check that len > 0.
 */
