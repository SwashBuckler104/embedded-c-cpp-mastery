/*
 * Solution 02 - Encode NVIC priorities
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdint.h>
#include <stdio.h>

/* ===================== SOLUTION ===================== */

static void split(uint32_t prigroup, uint32_t bits, uint32_t *pre_bits, uint32_t *sub_bits) {
    uint32_t g = prigroup & 7u;
    *pre_bits = (7u - g) > bits ? bits : 7u - g;
    *sub_bits = (g + bits) < 7u ? 0u : g + bits - 7u;
}

uint32_t nvic_encode(uint32_t prigroup, uint32_t preempt, uint32_t sub, uint32_t bits) {
    uint32_t pre_bits, sub_bits;
    split(prigroup, bits, &pre_bits, &sub_bits);
    return ((preempt & ((1u << pre_bits) - 1u)) << sub_bits) | (sub & ((1u << sub_bits) - 1u));
}

void nvic_decode(uint32_t priority, uint32_t prigroup, uint32_t bits, uint32_t *preempt,
                 uint32_t *sub) {
    uint32_t pre_bits, sub_bits;
    split(prigroup, bits, &pre_bits, &sub_bits);
    *preempt = (priority >> sub_bits) & ((1u << pre_bits) - 1u);
    *sub = priority & ((1u << sub_bits) - 1u);
}

uint8_t nvic_ipr_byte(uint32_t priority, uint32_t bits) {
    return (uint8_t)((priority << (8u - bits)) & 0xFFu);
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

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

static void test_all_preemption_with_four_bits(void) {
    /* PRIGROUP 3 on a 4-bit device: 4 preemption bits, 0 sub bits (FreeRTOS's requirement). */
    check_eq((uintmax_t)nvic_encode(3, 5, 0, 4), 5, __LINE__);
    check_eq((uintmax_t)nvic_encode(3, 15, 3, 4), 15, __LINE__); /* sub ignored: no sub bits */
    /* PRIGROUP 0..3 all give 4/0 on 4 bits */
    check_eq((uintmax_t)nvic_encode(0, 9, 0, 4), 9, __LINE__);
}

static void test_split_groups(void) {
    /* 2 pre bits, 2 sub bits */
    check_eq((uintmax_t)nvic_encode(5, 2, 1, 4), (uintmax_t)((2u << 2) | 1u), __LINE__);
    /* 1 pre bit, 3 sub bits */
    check_eq((uintmax_t)nvic_encode(6, 1, 5, 4), (uintmax_t)((1u << 3) | 5u), __LINE__);
    /* 0 pre bits, 4 sub bits */
    check_eq((uintmax_t)nvic_encode(7, 3, 9, 4), 9, __LINE__);
    /* oversized values masked */
    check_eq((uintmax_t)nvic_encode(5, 7, 7, 4), (uintmax_t)((3u << 2) | 3u), __LINE__);
    /* 3-bit device: 2 pre, 1 sub */
    check_eq((uintmax_t)nvic_encode(5, 3, 1, 3), (uintmax_t)((3u << 1) | 1u), __LINE__);
}

static void test_decode_inverts_encode(void) {
    for (uint32_t g = 0; g < 8; g++) {
        for (uint32_t pre = 0; pre < 16; pre++) {
            for (uint32_t sub = 0; sub < 16; sub++) {
                uint32_t p = nvic_encode(g, pre, sub, 4);
                uint32_t dp = 99, ds = 99;
                nvic_decode(p, g, 4, &dp, &ds);
                check_eq((uintmax_t)nvic_encode(g, dp, ds, 4), (uintmax_t)p, __LINE__);
            }
        }
    }
    uint32_t pre = 0, sub = 0;
    nvic_decode((2u << 2) | 1u, 5, 4, &pre, &sub);
    check_eq((uintmax_t)pre, 2, __LINE__);
    check_eq((uintmax_t)sub, 1, __LINE__);
}

static void test_ipr_byte_uses_the_top_bits(void) {
    check_eq((uintmax_t)nvic_ipr_byte(5, 4), 0x50, __LINE__);
    check_eq((uintmax_t)nvic_ipr_byte(15, 4), 0xF0, __LINE__);
    check_eq((uintmax_t)nvic_ipr_byte(5, 3), 0xA0, __LINE__);
    check_eq((uintmax_t)nvic_ipr_byte(1, 8), 0x01, __LINE__);
}

int main(void) {
    run("all preemption with four bits", test_all_preemption_with_four_bits);
    run("split groups", test_split_groups);
    run("decode inverts encode", test_decode_inverts_encode);
    run("ipr byte uses the top bits", test_ipr_byte_uses_the_top_bits);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
