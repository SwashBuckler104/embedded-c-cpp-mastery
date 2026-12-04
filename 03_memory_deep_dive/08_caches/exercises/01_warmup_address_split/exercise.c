/*
 * Exercise 01 - warm-up (15 min) - Where does an address go in the cache?
 *
 * A cache of size bytes with line-byte lines and ways lines per set has sets = size / (line *
 * ways). An address splits into three fields:
 *
 *      | tag (the rest) | set index: log2(sets) bits | offset in line: log2(line) bits |
 *
 * Two addresses compete for the same set if their set indices are equal, which happens every
 * size / ways bytes. A Cortex-M7 data cache is typically 16 KiB, 4-way, with 32-byte lines: 128
 * sets, so addresses 4 KiB apart share a set.
 *
 *     typedef struct { uint32_t size, line, ways; } cache_cfg_t;
 *     typedef struct { uint32_t offset, set; uint64_t tag; } cache_addr_t;
 *
 *     // Fill the geometry. False if size, line or ways is 0 or not a power of two, line < 4, or
 *     // the cache would have less than one set.
 *     bool cache_geometry(cache_cfg_t cfg, uint32_t *sets, unsigned *offset_bits,
 *                         unsigned *index_bits);
 *
 *     // Split an address (cfg already validated).
 *     cache_addr_t cache_split(cache_cfg_t cfg, uint64_t addr);
 *
 *     // Bytes between consecutive addresses that map to the same set: size / ways.
 *     uint32_t cache_alias_stride(cache_cfg_t cfg);
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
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

/* ===================== YOUR CODE ===================== */

bool cache_geometry(cache_cfg_t cfg, uint32_t *sets, unsigned *offset_bits, unsigned *index_bits) {
    /* TODO */
    *sets = cfg.size / cfg.line;
    *offset_bits = 0;
    *index_bits = 0;
    return true;
}

cache_addr_t cache_split(cache_cfg_t cfg, uint64_t addr) {
    /* TODO */
    (void)cfg;
    return (cache_addr_t){0, 0, addr};
}

uint32_t cache_alias_stride(cache_cfg_t cfg) {
    /* TODO */
    return cfg.size;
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

/*
 * HINTS (read one at a time)
 *
 * 1. offset = addr % line, set = (addr / line) % sets, tag = addr / line / sets. With powers of
 *    two those are masks and shifts.
 */
