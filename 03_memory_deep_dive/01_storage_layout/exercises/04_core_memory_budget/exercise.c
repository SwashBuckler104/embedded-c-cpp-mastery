/*
 * Exercise 04 - core (15 min) - Will it fit? A flash and RAM budget
 *
 * Release engineering on an MCU always includes the question "do we still fit, and how much
 * headroom is left?" Given section sizes (from arm-none-eabi-size or the map file) and the
 * part's memory, compute the budget.
 *
 *     typedef struct {
 *         size_t text, rodata, data, bss;   // section sizes in bytes
 *     } image_sizes_t;
 *     typedef struct {
 *         size_t flash_size, ram_size;      // bytes on the part
 *         size_t stack_size, heap_size;     // reserved by the linker script
 *     } mem_config_t;
 *     typedef struct {
 *         size_t flash_used, ram_used;
 *         size_t flash_free, ram_free;      // 0 when the region overflows
 *         bool fits;
 *     } budget_t;
 *
 *     budget_t compute_budget(const image_sizes_t *img, const mem_config_t *cfg);
 *
 * RULES
 *   - Flash holds .text, .rodata *and the load image of .data*.
 *   - RAM holds .data, .bss, the stack and the heap.
 *   - Each section is padded up to a multiple of 4 bytes before summing, as the linker script's
 *     ALIGN(4) does.
 *   - Sums must not wrap. Absurd sizes (near SIZE_MAX) mean "doesn't fit", never a small wrapped
 *     number.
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
    size_t text, rodata, data, bss;
} image_sizes_t;
typedef struct {
    size_t flash_size, ram_size;
    size_t stack_size, heap_size;
} mem_config_t;
typedef struct {
    size_t flash_used, ram_used;
    size_t flash_free, ram_free;
    bool fits;
} budget_t;

/* ===================== YOUR CODE ===================== */

budget_t compute_budget(const image_sizes_t *img, const mem_config_t *cfg) {
    (void)img;
    (void)cfg;
    budget_t b = {0, 0, 0, 0, false};
    return b; /* TODO */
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

static const mem_config_t kF401 = {512u * 1024u, 96u * 1024u, 4096u, 0u};

static void test_typical_image(void) {
    const image_sizes_t img = {40000u, 6000u, 1200u, 20000u};
    const budget_t b = compute_budget(&img, &kF401);
    check_eq((uintmax_t)b.flash_used, (uintmax_t)(40000u + 6000u + 1200u), __LINE__);
    check_eq((uintmax_t)b.ram_used, (uintmax_t)(1200u + 20000u + 4096u), __LINE__);
    check_eq((uintmax_t)b.flash_free, (uintmax_t)(512u * 1024u - 47200u), __LINE__);
    check_eq((uintmax_t)b.ram_free, (uintmax_t)(96u * 1024u - 25296u), __LINE__);
    check(b.fits, __LINE__);
}

static void test_sections_are_padded_to_4(void) {
    const image_sizes_t img = {1u, 2u, 3u, 5u};
    const mem_config_t cfg = {1024u, 1024u, 6u, 1u};
    const budget_t b = compute_budget(&img, &cfg);
    check_eq((uintmax_t)b.flash_used, (uintmax_t)(4u + 4u + 4u), __LINE__);
    check_eq((uintmax_t)b.ram_used, (uintmax_t)(4u + 8u + 8u + 4u), __LINE__);
}

static void test_ram_overflow_detected(void) {
    const image_sizes_t img = {1000u, 0u, 50000u, 50000u}; /* 100 KB of RAM data */
    const budget_t b = compute_budget(&img, &kF401);
    check(!b.fits, __LINE__);
    check_eq((uintmax_t)b.ram_free, 0u, __LINE__);
    check(b.flash_free > 0u, __LINE__);
}

static void test_exact_fit_and_no_wraparound(void) {
    const image_sizes_t exact = {512u * 1024u - 8u, 0u, 8u, 96u * 1024u - 8u - 4096u};
    check(compute_budget(&exact, &kF401).fits, __LINE__);
    const image_sizes_t absurd = {SIZE_MAX - 1u, SIZE_MAX - 1u, 4u, 0u};
    const budget_t b = compute_budget(&absurd, &kF401);
    check(!b.fits, __LINE__);
    check_eq((uintmax_t)b.flash_free, 0u, __LINE__);
}

int main(void) {
    run("typical image", test_typical_image);
    run("sections are padded to 4", test_sections_are_padded_to_4);
    run("ram overflow detected", test_ram_overflow_detected);
    run("exact fit and no wraparound", test_exact_fit_and_no_wraparound);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. The commonly forgotten term is .data counted twice: once in flash (initial values) and once
 *    in RAM.
 *
 * 2. Write static bool add_sat(size_t a, size_t b, size_t *out) that refuses to overflow.
 *
 * 3. align4(x) = (x + 3) & ~3, which can itself overflow near SIZE_MAX.
 */
