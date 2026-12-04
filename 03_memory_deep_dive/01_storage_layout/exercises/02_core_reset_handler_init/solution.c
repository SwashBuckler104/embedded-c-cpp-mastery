/*
 * Solution 02 - Write the reset handler's memory initialisation
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== SOLUTION ===================== */

void crt_init_memory(const uint32_t *load_addr, uint32_t *data_start, uint32_t *data_end,
                     uint32_t *bss_start, uint32_t *bss_end) {
    const uint32_t *src = load_addr;
    for (uint32_t *dst = data_start; dst < data_end;) {
        *dst++ = *src++;
    }
    for (uint32_t *dst = bss_start; dst < bss_end;) {
        *dst++ = 0u;
    }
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

static int check_mem(const void *got, const void *want, size_t n, int line) {
    const unsigned char *g = (const unsigned char *)got;
    const unsigned char *w = (const unsigned char *)want;
    for (size_t i = 0; i < n; i++) {
        if (g[i] != w[i]) {
            printf("      line %d: byte %zu is 0x%02X, expected 0x%02X\n", line, i, (unsigned)g[i],
                   (unsigned)w[i]);
            failures++;
            return 0;
        }
    }
    return 1;
}

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

#define GUARD 0xDEADBEEFu

static void test_copies_data_and_zeroes_bss(void) {
    static const uint32_t flash_image[4] = {0x11111111u, 0x22222222u, 0x33333333u, 0x44444444u};
    /* RAM: guard | .data (4 words) | .bss (6 words) | guard, all garbage at "reset" */
    uint32_t ram[12];
    for (int i = 0; i < 12; i++) {
        ram[i] = GUARD;
    }
    uint32_t *data = &ram[1];
    uint32_t *bss = &ram[5];
    crt_init_memory(flash_image, data, data + 4, bss, bss + 6);
    check_mem(data, flash_image, sizeof flash_image, __LINE__);
    for (int i = 0; i < 6; i++) {
        check_eq((uintmax_t)bss[i], 0u, __LINE__);
    }
    check_eq((uintmax_t)ram[0], (uintmax_t)GUARD, __LINE__);
    check_eq((uintmax_t)ram[11], (uintmax_t)GUARD, __LINE__);
}

static void test_empty_regions(void) {
    uint32_t ram[3] = {GUARD, GUARD, GUARD};
    crt_init_memory(NULL, &ram[1], &ram[1], &ram[1], &ram[1]);
    check_eq((uintmax_t)ram[0], (uintmax_t)GUARD, __LINE__);
    check_eq((uintmax_t)ram[1], (uintmax_t)GUARD, __LINE__);
    check_eq((uintmax_t)ram[2], (uintmax_t)GUARD, __LINE__);
}

static void test_only_bss(void) {
    uint32_t ram[4] = {GUARD, 7u, 8u, GUARD};
    crt_init_memory(NULL, &ram[1], &ram[1], &ram[1], &ram[3]);
    check_eq((uintmax_t)ram[1], 0u, __LINE__);
    check_eq((uintmax_t)ram[2], 0u, __LINE__);
    check_eq((uintmax_t)ram[3], (uintmax_t)GUARD, __LINE__);
}

int main(void) {
    run("copies data and zeroes bss", test_copies_data_and_zeroes_bss);
    run("empty regions", test_empty_regions);
    run("only bss", test_only_bss);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
