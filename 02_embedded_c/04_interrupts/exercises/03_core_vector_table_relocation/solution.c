/*
 * Solution 03 - Relocate the vector table to RAM
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef void (*vector_t)(void);

/* ===================== SOLUTION ===================== */

uint32_t vtor_alignment(uint32_t num_vectors) {
    uint64_t bytes = (uint64_t)num_vectors * sizeof(vector_t);
    uint32_t align = 128u;
    while (align < bytes) {
        align <<= 1;
    }
    return align;
}

vector_t *vector_table_relocate(const vector_t *flash_table, uint32_t num_vectors, void *ram,
                                size_t ram_bytes) {
    uintptr_t align = vtor_alignment(num_vectors);
    size_t table_bytes = (size_t)num_vectors * sizeof(vector_t);
    uintptr_t start = (uintptr_t)ram;
    uintptr_t a = (start + align - 1u) & ~(align - 1u);
    if (a - start > ram_bytes || table_bytes > ram_bytes - (a - start)) {
        return NULL;
    }
    vector_t *table = (vector_t *)a;
    memcpy(table, flash_table, table_bytes);
    return table;
}

bool vector_table_set(vector_t *table, uint32_t num_vectors, int32_t irqn, vector_t handler) {
    int64_t index = (int64_t)irqn + 16;
    if (index < 2 || index >= (int64_t)num_vectors) {
        return false; /* 0 is the stack pointer, 1 is Reset */
    }
    table[index] = handler;
    return true;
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
