/*
 * Exercise 07 - interview (30-40 min) - CAN arbitration and acceptance filters
 *
 * On a CAN bus a 0 bit is dominant and a 1 is recessive: if any node drives 0, the bus reads 0.
 * Every transmitter reads the bus back while it sends the arbitration field. A node that sends
 * a 1 and reads a 0 has lost, stops at once, and retries later. The winner never notices there
 * was a contest. So the frame whose arbitration bits are numerically lowest wins, with no time
 * lost.
 *
 * The arbitration bits, in order on the wire:
 *
 *      standard (11-bit ID): ID10 ... ID0 | RTR | IDE=0
 *      extended (29-bit ID): ID28 ... ID18 | SRR=1 | IDE=1 | ID17 ... ID0 | RTR
 *      RTR: 0 for a data frame, 1 for a remote (request) frame
 *
 * A receiver's hardware filter accepts an ID when (id & mask) == (filter & mask): mask bits of
 * 1 must match, and mask bits of 0 don't matter.
 *
 *     typedef struct { uint32_t id; bool extended; bool remote; } can_hdr_t;
 *
 *     // Index of the frame that wins when all n start at the same time; -1 if n is 0. Frames
 *     // with identical arbitration fields must never exist on one bus; return the lowest index
 *     // if they do.
 *     int can_arbitration_winner(const can_hdr_t *f, size_t n);
 *
 *     // The tightest single filter that accepts every ID in ids (id_bits is 11 or 29): mask has
 *     // a 1 exactly where all IDs agree, within the low id_bits bits. Returns false if n is 0.
 *     bool can_filter_for(const uint32_t *ids, size_t n, unsigned id_bits, uint32_t *filter,
 *                         uint32_t *mask);
 *
 *     // How many of the 2^id_bits possible IDs the filter accepts.
 *     uint32_t can_filter_count(uint32_t mask, unsigned id_bits);
 *
 * Follow-ups an interviewer may ask: why can't two nodes send the same ID? Why does a standard
 * frame beat an extended frame with the same 11 leading bits? What does a filter that accepts
 * too much cost?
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

typedef struct {
    uint32_t id;
    bool extended;
    bool remote;
} can_hdr_t;

/* ===================== YOUR CODE ===================== */

int can_arbitration_winner(const can_hdr_t *f, size_t n) {
    /* TODO: lowest ID, ignoring frame types */
    int best = -1;
    for (size_t i = 0; i < n; i++) {
        if (best < 0 || f[i].id < f[best].id) {
            best = (int)i;
        }
    }
    return best;
}

bool can_filter_for(const uint32_t *ids, size_t n, unsigned id_bits, uint32_t *filter,
                    uint32_t *mask) {
    /* TODO */
    (void)id_bits;
    if (n == 0u) {
        return false;
    }
    *filter = ids[0];
    *mask = 0xFFFFFFFFu;
    return true;
}

uint32_t can_filter_count(uint32_t mask, unsigned id_bits) {
    /* TODO */
    (void)mask;
    (void)id_bits;
    return 1;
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

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

#define STD(id) {(id), false, false}
#define STD_RTR(id) {(id), false, true}
#define EXT(id) {(id), true, false}
#define EXT_RTR(id) {(id), true, true}

static void test_lowest_standard_id_wins(void) {
    const can_hdr_t f[] = {STD(0x123), STD(0x122), STD(0x7FF)};
    check_eq((uintmax_t)can_arbitration_winner(f, 3), 1, __LINE__);
    check_eq((uintmax_t)can_arbitration_winner(f, 0), (uintmax_t)(-1), __LINE__);
}

static void test_data_beats_remote_with_the_same_id(void) {
    const can_hdr_t f[] = {STD_RTR(0x100), STD(0x100)};
    check_eq((uintmax_t)can_arbitration_winner(f, 2), 1, __LINE__);
    const can_hdr_t g[] = {EXT_RTR(0x18FF1234), EXT(0x18FF1234)};
    check_eq((uintmax_t)can_arbitration_winner(g, 2), 1, __LINE__);
}

static void test_standard_beats_extended_with_the_same_base(void) {
    const can_hdr_t f[] = {EXT(0x100u << 18), STD(0x100)};
    check_eq((uintmax_t)can_arbitration_winner(f, 2), 1, __LINE__);
    const can_hdr_t g[] = {EXT((0x100u << 18) | 5u), STD_RTR(0x100)}; /* even a remote frame */
    check_eq((uintmax_t)can_arbitration_winner(g, 2), 1, __LINE__);
    const can_hdr_t h[] = {STD(0x101), EXT(0x100u << 18 | 0x3FFFFu)}; /* lower base wins first */
    check_eq((uintmax_t)can_arbitration_winner(h, 2), 1, __LINE__);
}

static void test_extended_ids_compare_all_29_bits(void) {
    const can_hdr_t f[] = {EXT(0x18FF1234), EXT(0x18FF1200), EXT(0x18FF1201)};
    check_eq((uintmax_t)can_arbitration_winner(f, 3), 1, __LINE__);
    const can_hdr_t g[] = {EXT(0x0CF00400), EXT(0x18FEF100), STD(0x700)};
    check_eq((uintmax_t)can_arbitration_winner(g, 3), 0, __LINE__); /* base 0x33C beats 0x700 */
}

static void test_filters(void) {
    uint32_t filter = 0, mask = 0;
    const uint32_t group[] = {0x120, 0x121, 0x122, 0x123};
    if (!check(can_filter_for(group, 4, 11, &filter, &mask), __LINE__)) return;
    check_eq((uintmax_t)mask, 0x7FCu, __LINE__);
    check_eq((uintmax_t)filter, 0x120u, __LINE__);
    check_eq((uintmax_t)can_filter_count(mask, 11), 4u, __LINE__); /* exact */

    const uint32_t apart[] = {0x100, 0x200};
    if (!check(can_filter_for(apart, 2, 11, &filter, &mask), __LINE__)) return;
    check_eq((uintmax_t)mask, 0x4FFu, __LINE__);
    check_eq((uintmax_t)filter, 0x000u, __LINE__);
    /* 0x000, 0x100, 0x200, 0x300: two extra */
    check_eq((uintmax_t)can_filter_count(mask, 11), 4u, __LINE__);

    const uint32_t one[] = {0x18FF1234};
    if (!check(can_filter_for(one, 1, 29, &filter, &mask), __LINE__)) return;
    check_eq((uintmax_t)mask, 0x1FFFFFFFu, __LINE__);
    check_eq((uintmax_t)filter, 0x18FF1234u, __LINE__);
    check_eq((uintmax_t)can_filter_count(mask, 29), 1u, __LINE__);
    check_eq((uintmax_t)can_filter_count(0, 11), 2048u, __LINE__);
    check(!can_filter_for(one, 0, 11, &filter, &mask), __LINE__);
}

int main(void) {
    run("lowest standard id wins", test_lowest_standard_id_wins);
    run("data beats remote with the same id", test_data_beats_remote_with_the_same_id);
    run("standard beats extended with the same base",
        test_standard_beats_extended_with_the_same_base);
    run("extended ids compare all 29 bits", test_extended_ids_compare_all_29_bits);
    run("filters", test_filters);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Build each frame's arbitration bits as a number, left-aligned in 32 bits (13 bits for
 *    standard, 32 for extended), then pick the smallest. Frames of different types always differ
 *    within the first 13 bits, because of IDE.
 *
 * 2. Bits where all IDs agree: ~(ids[0] ^ ids[i]) accumulated with & over all i, limited to (1u <<
 *    id_bits) - 1.
 *
 * 3. Two nodes sending the same ID with different data both win arbitration and then collide in
 *    the data field: bit errors, error frames, and eventually error-passive or bus-off.
 */
