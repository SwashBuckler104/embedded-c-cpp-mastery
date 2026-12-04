/*
 * Exercise 02 - core (15-20 min) - Write the reset handler's memory initialisation
 *
 * Before main() runs on an MCU, the startup code must copy .data's initial values from flash to
 * RAM and zero .bss. Implement that, against simulated memory regions passed in as pointers. On
 * the target, the linker script symbols _sidata, _sdata, _edata, _sbss and _ebss would be
 * passed in.
 *
 *     // Copy words [data_start, data_end) from load_addr; zero words [bss_start, bss_end).
 *     // Any region may be empty (start == end). All pointers are 4-byte aligned.
 *     void crt_init_memory(const uint32_t *load_addr, uint32_t *data_start, uint32_t *data_end,
 *                          uint32_t *bss_start, uint32_t *bss_end);
 *
 * RULES
 *   - Word-at-a-time loops, no memcpy/memset. On a real target, think about whether library code
 *     may run before .data and .bss exist.
 *   - Don't write a single word outside the two regions (the checks test the guard words around
 *     them).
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

/* ===================== YOUR CODE ===================== */

void crt_init_memory(const uint32_t *load_addr, uint32_t *data_start, uint32_t *data_end,
                     uint32_t *bss_start, uint32_t *bss_end) {
    /* TODO: copy .data, zero .bss */
    (void)load_addr;
    (void)data_start;
    (void)data_end;
    (void)bss_start;
    (void)bss_end;
}

/* ============ CHECKS (no need to edit below) ============ */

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

/*
 * HINTS (read one at a time)
 *
 * 1. for (uint32_t *d = data_start; d < data_end; ) *d++ = *src++;
 *
 * 2. Use < rather than != for the loop condition. If the linker script ever produces an odd size,
 *    != would run off the end of RAM.
 *
 * 3. GCC may turn your loops into memcpy/memset calls (-ftree-loop-distribute-patterns). That's
 *    harmless here because newlib's versions don't need initialised data, but it's a classic
 *    startup-code surprise. -fno-builtin or -ffreestanding prevents it.
 *
 * FOLLOW-UP QUESTIONS
 *   - Why doesn't .bss take any flash? What does arm-none-eabi-size report for it?
 *   - What else does a real reset handler do before main (FPU enable, clock setup, C++ static
 *     constructors through __libc_init_array, copying .ramfunc code to RAM)?
 *   - How would you make a region survive a software reset? (A .noinit section, see exercise 06.)
 */
