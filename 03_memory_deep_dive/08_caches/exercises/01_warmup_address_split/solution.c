/*
 * Solution 01 - Where does an address go in the cache?
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

typedef struct {
    uint32_t size, line, ways;
} cache_cfg_t;

typedef struct {
    uint32_t offset, set;
    uint64_t tag;
} cache_addr_t;

/* ===================== SOLUTION ===================== */

static bool is_pow2(uint32_t x) { return x != 0u && (x & (x - 1u)) == 0u; }

static unsigned log2_u32(uint32_t x) {
    unsigned n = 0;
    while (x > 1u) {
        x >>= 1;
        n++;
    }
    return n;
}

bool cache_geometry(cache_cfg_t cfg, uint32_t *sets, unsigned *offset_bits, unsigned *index_bits) {
    if (!is_pow2(cfg.size) || !is_pow2(cfg.line) || !is_pow2(cfg.ways) || cfg.line < 4u ||
        (uint64_t)cfg.line * cfg.ways > cfg.size) {
        return false;
    }
    *sets = cfg.size / (cfg.line * cfg.ways);
    *offset_bits = log2_u32(cfg.line);
    *index_bits = log2_u32(*sets);
    return true;
}

cache_addr_t cache_split(cache_cfg_t cfg, uint64_t addr) {
    const uint32_t sets = cfg.size / (cfg.line * cfg.ways);
    const uint64_t block = addr / cfg.line;
    return (cache_addr_t){(uint32_t)(addr % cfg.line), (uint32_t)(block % sets), block / sets};
}

uint32_t cache_alias_stride(cache_cfg_t cfg) { return cfg.size / cfg.ways; }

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

static const cache_cfg_t kM7 = {16384, 32, 4};
static const cache_cfg_t kL1d = {32768, 64, 8};

static void test_geometry(void) {
    uint32_t sets = 0;
    unsigned off = 0, idx = 0;
    if (!check(cache_geometry(kM7, &sets, &off, &idx), __LINE__)) return;
    check_eq((uintmax_t)sets, 128u, __LINE__);
    check_eq((uintmax_t)off, 5u, __LINE__);
    check_eq((uintmax_t)idx, 7u, __LINE__);
    if (!check(cache_geometry(kL1d, &sets, &off, &idx), __LINE__)) return;
    check_eq((uintmax_t)sets, 64u, __LINE__);
    check_eq((uintmax_t)off, 6u, __LINE__);
    check_eq((uintmax_t)idx, 6u, __LINE__);
    /* fully associative */
    if (!check(cache_geometry((cache_cfg_t){4096, 32, 128}, &sets, &off, &idx), __LINE__)) return;
    check_eq((uintmax_t)sets, 1u, __LINE__);
    check_eq((uintmax_t)idx, 0u, __LINE__);
    check(!cache_geometry((cache_cfg_t){12288, 32, 4}, &sets, &off, &idx), __LINE__);
    check(!cache_geometry((cache_cfg_t){16384, 24, 4}, &sets, &off, &idx), __LINE__);
    check(!cache_geometry((cache_cfg_t){16384, 2, 4}, &sets, &off, &idx), __LINE__);
    check(!cache_geometry((cache_cfg_t){16384, 32, 0}, &sets, &off, &idx), __LINE__);
    check(!cache_geometry((cache_cfg_t){1024, 64, 32}, &sets, &off, &idx), __LINE__);
}

static void test_splitting(void) {
    cache_addr_t a = cache_split(kM7, 0x20001234u);
    check_eq((uintmax_t)a.offset, 0x14u, __LINE__);
    check_eq((uintmax_t)a.set, 0x11u, __LINE__);
    check_eq((uintmax_t)a.tag, 0x20001u, __LINE__);
    const cache_addr_t b = cache_split(kM7, 0x20003234u); /* 8 KiB later: same set */
    check_eq((uintmax_t)b.set, (uintmax_t)a.set, __LINE__);
    check((uintmax_t)b.tag != (uintmax_t)a.tag, __LINE__);
    a = cache_split(kL1d, 0x7FFD12345678ull);
    check_eq((uintmax_t)a.offset, 0x38u, __LINE__);
    check_eq((uintmax_t)a.set, 0x19u, __LINE__);
    check_eq((uintmax_t)a.tag, 0x7FFD12345ull, __LINE__);
}

static void test_alias_stride(void) {
    check_eq((uintmax_t)cache_alias_stride(kM7), 4096u, __LINE__);
    check_eq((uintmax_t)cache_alias_stride(kL1d), 4096u, __LINE__);
    check_eq((uintmax_t)cache_alias_stride((cache_cfg_t){4096, 32, 1}), 4096u, __LINE__);
    for (uint64_t k = 0; k < 4; k++) {
        check_eq((uintmax_t)cache_split(kM7, 0x20000040u + k * 4096u).set,
                 (uintmax_t)cache_split(kM7, 0x20000040u).set, __LINE__);
    }
}

int main(void) {
    run("geometry", test_geometry);
    run("splitting", test_splitting);
    run("alias stride", test_alias_stride);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
