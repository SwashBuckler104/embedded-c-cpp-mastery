/*
 * Solution 07 - CAN arbitration and acceptance filters
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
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

/* ===================== SOLUTION ===================== */

/* The arbitration bits, left-aligned in 32 bits: a smaller value wins. */
static uint32_t arbitration_bits(const can_hdr_t *h) {
    const uint32_t rtr = h->remote ? 1u : 0u;
    if (!h->extended) {
        const uint32_t bits = (h->id & 0x7FFu) << 2 | rtr << 1 | 0u; /* ID, RTR, IDE=0 */
        return bits << (32 - 13);
    }
    const uint32_t base = (h->id >> 18) & 0x7FFu;
    const uint32_t ext = h->id & 0x3FFFFu;
    return base << 21 | 1u << 20 | 1u << 19 | ext << 1 | rtr; /* ID28..18, SRR, IDE, ID17..0, RTR */
}

int can_arbitration_winner(const can_hdr_t *f, size_t n) {
    int best = -1;
    uint32_t best_bits = 0;
    for (size_t i = 0; i < n; i++) {
        const uint32_t b = arbitration_bits(&f[i]);
        if (best < 0 || b < best_bits) {
            best = (int)i;
            best_bits = b;
        }
    }
    return best;
}

bool can_filter_for(const uint32_t *ids, size_t n, unsigned id_bits, uint32_t *filter,
                    uint32_t *mask) {
    if (n == 0u || id_bits == 0u || id_bits > 31u) {
        return false;
    }
    const uint32_t all = (1u << id_bits) - 1u;
    uint32_t agree = all;
    for (size_t i = 1; i < n; i++) {
        agree &= ~(ids[0] ^ ids[i]);
    }
    *mask = agree;
    *filter = ids[0] & agree;
    return true;
}

uint32_t can_filter_count(uint32_t mask, unsigned id_bits) {
    const uint32_t all = (1u << id_bits) - 1u;
    unsigned free_bits = 0;
    for (unsigned b = 0; b < id_bits; b++) {
        if (((mask & all) >> b & 1u) == 0u) {
            free_bits++;
        }
    }
    return 1u << free_bits;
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
