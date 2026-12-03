/*
 * Exercise 03 - core (25-30 min) - Relocate the vector table to RAM
 *
 * Bootloaders and firmware that installs interrupt handlers at run time copy the vector table
 * from flash into RAM and point SCB->VTOR at the copy. VTOR has an alignment rule: the table
 * must be aligned to its size rounded up to the next power of two, with a minimum of 128 bytes
 * (32 words). A table of 98 entries (392 bytes) therefore needs 512-byte alignment. A
 * misaligned table silently makes the core fetch handlers from the wrong address.
 *
 *     typedef void (*vector_t)(void);
 *
 *     uint32_t vtor_alignment(uint32_t num_vectors);           // bytes: power of two, >= 128
 *
 *     // Copy num_vectors entries from flash_table into the RAM area [ram, ram + ram_bytes).
 *     // Picks the first suitably aligned address in the area, returns it (or NULL if there's no
 *     // room).
 *     vector_t *vector_table_relocate(const vector_t *flash_table, uint32_t num_vectors,
 *                                     void *ram, size_t ram_bytes);
 *
 *     // Install a handler for device interrupt irqn (CMSIS numbering: exception = irqn + 16).
 *     // Returns false for irqn < -14 or beyond the table, or for -15 (Reset), which can't be
 *     // replaced at run time.
 *     bool vector_table_set(vector_t *table, uint32_t num_vectors, int32_t irqn, vector_t handler);
 *
 * Entry 0 is the initial stack pointer (stored as a pointer-sized value), entry 1 is Reset,
 * entries 2-15 are the system exceptions, and entry 16 + n is device IRQ n.
 *
 * Expected complexity: O(num_vectors).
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
#include <string.h>

typedef void (*vector_t)(void);

/* ===================== YOUR CODE ===================== */

uint32_t vtor_alignment(uint32_t num_vectors) {
    /* TODO */
    (void)num_vectors;
    return 4;
}

vector_t *vector_table_relocate(const vector_t *flash_table, uint32_t num_vectors, void *ram,
                                size_t ram_bytes) {
    /* TODO */
    (void)flash_table;
    (void)num_vectors;
    (void)ram;
    (void)ram_bytes;
    return NULL;
}

bool vector_table_set(vector_t *table, uint32_t num_vectors, int32_t irqn, vector_t handler) {
    /* TODO */
    (void)table;
    (void)num_vectors;
    (void)irqn;
    (void)handler;
    return false;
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

static int g_which;
static void h_default(void) { g_which = 1; }
static void h_uart(void) { g_which = 2; }
static void h_nmi(void) { g_which = 3; }

#define N 98u /* e.g. 16 system entries + 82 device IRQs */

static vector_t g_flash[N];
static _Alignas(4096) uint8_t g_ram[8192];

static void build_flash(void) {
    for (uint32_t i = 0; i < N; i++) {
        g_flash[i] = h_default;
    }
}

static void test_alignment_rule(void) {
    check_eq((uintmax_t)vtor_alignment(1), 128, __LINE__);
    check_eq((uintmax_t)vtor_alignment(128 / sizeof(vector_t)), 128, __LINE__);
    check_eq((uintmax_t)vtor_alignment(128 / sizeof(vector_t) + 1), 256, __LINE__);
    uint32_t a = vtor_alignment(N);
    check(a >= N * sizeof(vector_t), __LINE__);
    check((a & (a - 1)) == 0, __LINE__);
    check(a / 2 < N * sizeof(vector_t), __LINE__); /* the smallest such power of two */
}

static void test_relocate_copies_to_an_aligned_address(void) {
    build_flash();
    /* Start the area at an awkward offset so the aligner has work to do. */
    vector_t *t = vector_table_relocate(g_flash, N, g_ram + 40, sizeof g_ram - 40);
    if (!check(t != NULL, __LINE__)) return;
    uint32_t align = vtor_alignment(N);
    check_eq((uintmax_t)((uintptr_t)t % align), 0, __LINE__);
    check((uint8_t *)t >= g_ram + 40, __LINE__);
    check((uint8_t *)(t + N) <= g_ram + sizeof g_ram, __LINE__);
    check(memcmp(t, g_flash, N * sizeof(vector_t)) == 0, __LINE__);
}

static void test_no_room_returns_null(void) {
    build_flash();
    check(vector_table_relocate(g_flash, N, g_ram + 8, N * sizeof(vector_t)) == NULL, __LINE__);
    check(vector_table_relocate(g_flash, N, g_ram, 16) == NULL, __LINE__);
}

static void test_install_handlers(void) {
    build_flash();
    vector_t *t = vector_table_relocate(g_flash, N, g_ram, sizeof g_ram);
    if (!check(t != NULL, __LINE__)) return;
    check(vector_table_set(t, N, 37, h_uart), __LINE__);
    t[16 + 37]();
    check_eq((uintmax_t)g_which, 2, __LINE__);
    check(vector_table_set(t, N, -14, h_nmi), __LINE__); /* NMI */
    t[2]();
    check_eq((uintmax_t)g_which, 3, __LINE__);
    check(!vector_table_set(t, N, -15, h_uart), __LINE__); /* Reset */
    check(!vector_table_set(t, N, -16, h_uart), __LINE__);
    check(!vector_table_set(t, N, (int32_t)N - 16, h_uart), __LINE__); /* one past the end */
    check(vector_table_set(t, N, (int32_t)N - 17, h_uart), __LINE__);  /* the last IRQ */
    check(g_flash[16 + 37] == h_default, __LINE__);                    /* flash copy untouched */
}

int main(void) {
    run("alignment rule", test_alignment_rule);
    run("relocate copies to an aligned address", test_relocate_copies_to_an_aligned_address);
    run("no room returns null", test_no_room_returns_null);
    run("install handlers", test_install_handlers);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Next power of two of x: start at 128 and double while it's below x * sizeof(vector_t). (On a
 *    real Cortex-M a vector is 4 bytes. This host version uses sizeof(vector_t), so it works with
 *    8-byte pointers too.)
 *
 * 2. Align up: uintptr_t a = ((uintptr_t)ram + align - 1) & ~(uintptr_t)(align - 1);, then check
 *    that a + table_bytes still fits in the area.
 *
 * 3. irqn -15 is Reset (index 1). Valid indices to set are 2 (irqn -14, NMI) up to num_vectors -
 *    1.
 */
