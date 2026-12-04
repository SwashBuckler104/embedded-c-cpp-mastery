/*
 * Solution 04 - Will it fit? A flash and RAM budget
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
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

/* ===================== SOLUTION ===================== */

/* Saturating helpers: SIZE_MAX means "overflowed". */
static size_t align4(size_t x) { return (x > SIZE_MAX - 3u) ? SIZE_MAX : ((x + 3u) & ~(size_t)3u); }

static size_t add_sat(size_t a, size_t b) { return (a > SIZE_MAX - b) ? SIZE_MAX : a + b; }

budget_t compute_budget(const image_sizes_t *img, const mem_config_t *cfg) {
    budget_t b;
    const size_t data = align4(img->data);
    b.flash_used = add_sat(add_sat(align4(img->text), align4(img->rodata)), data);
    b.ram_used = add_sat(add_sat(data, align4(img->bss)),
                         add_sat(align4(cfg->stack_size), align4(cfg->heap_size)));
    const bool flash_ok = b.flash_used != SIZE_MAX && b.flash_used <= cfg->flash_size;
    const bool ram_ok = b.ram_used != SIZE_MAX && b.ram_used <= cfg->ram_size;
    b.flash_free = flash_ok ? cfg->flash_size - b.flash_used : 0u;
    b.ram_free = ram_ok ? cfg->ram_size - b.ram_used : 0u;
    b.fits = flash_ok && ram_ok;
    return b;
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
