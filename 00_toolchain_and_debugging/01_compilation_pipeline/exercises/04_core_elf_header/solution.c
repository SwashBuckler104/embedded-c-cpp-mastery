/*
 * Solution 04 - Parse an ELF header
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    uint16_t type;
    uint16_t machine;
    uint64_t entry;
    uint64_t phoff;
    uint64_t shoff;
    uint16_t phentsize, phnum, shentsize, shnum, shstrndx;
} elf_info_t;
typedef enum {
    ELF_OK,
    ELF_TOO_SHORT,
    ELF_BAD_MAGIC,
    ELF_NOT_64,
    ELF_NOT_LE,
    ELF_BAD_TABLE
} elf_status_t;

/* ===================== SOLUTION ===================== */

static uint16_t le16(const uint8_t *p) { return (uint16_t)(p[0] | (unsigned)p[1] << 8); }
static uint32_t le32(const uint8_t *p) {
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}
static uint64_t le64(const uint8_t *p) { return (uint64_t)le32(p) | (uint64_t)le32(p + 4) << 32; }

/* [off, off + count * entsize) inside [0, len), without overflow. */
static bool table_fits(uint64_t off, uint16_t count, uint16_t entsize, size_t len) {
    uint64_t bytes = (uint64_t)count * entsize; /* at most 65535^2: no overflow */
    return off <= len && bytes <= (uint64_t)len - off;
}

elf_status_t elf_parse_header(const uint8_t *img, size_t len, elf_info_t *out) {
    if (len < 64) {
        return ELF_TOO_SHORT;
    }
    if (img[0] != 0x7F || img[1] != 'E' || img[2] != 'L' || img[3] != 'F') {
        return ELF_BAD_MAGIC;
    }
    if (img[4] != 2) {
        return ELF_NOT_64;
    }
    if (img[5] != 1) {
        return ELF_NOT_LE;
    }
    elf_info_t e = {
        .type = le16(img + 16),
        .machine = le16(img + 18),
        .entry = le64(img + 24),
        .phoff = le64(img + 32),
        .shoff = le64(img + 40),
        .phentsize = le16(img + 54),
        .phnum = le16(img + 56),
        .shentsize = le16(img + 58),
        .shnum = le16(img + 60),
        .shstrndx = le16(img + 62),
    };
    if ((e.shnum > 0 && e.shentsize != 64) || (e.phnum > 0 && e.phentsize != 56) ||
        !table_fits(e.shoff, e.shnum, e.shentsize, len) ||
        !table_fits(e.phoff, e.phnum, e.phentsize, len) ||
        (e.shnum > 0 && e.shstrndx >= e.shnum)) {
        return ELF_BAD_TABLE;
    }
    *out = e;
    return ELF_OK;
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

/* Read this program's own executable into memory. */
static uint8_t *read_self(size_t *len) {
    FILE *f = fopen("/proc/self/exe", "rb");
    if (f == NULL) {
        return NULL;
    }
    size_t cap = 1u << 20, n = 0;
    uint8_t *buf = malloc(cap);
    while (buf != NULL) {
        n += fread(buf + n, 1, cap - n, f);
        if (n < cap) {
            break;
        }
        uint8_t *bigger = realloc(buf, cap * 2);
        if (bigger == NULL) {
            free(buf);
            buf = NULL;
            break;
        }
        buf = bigger;
        cap *= 2;
    }
    fclose(f);
    *len = n;
    return buf;
}

static void put16(uint8_t *p, uint16_t v) {
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
}

static void test_parses_its_own_executable(void) {
    size_t len = 0;
    uint8_t *img = read_self(&len);
    if (!check(img != NULL, __LINE__)) return;
    elf_info_t e;
    memset(&e, 0, sizeof e);
    if (!check(elf_parse_header(img, len, &e) == ELF_OK, __LINE__)) return;
#if defined(__x86_64__)
    check_eq((uintmax_t)e.machine, 62, __LINE__);
#elif defined(__aarch64__)
    check_eq((uintmax_t)e.machine, 183, __LINE__);
#endif
    check(e.type == 2 || e.type == 3, __LINE__); /* EXEC, or DYN for a PIE */
    check(e.entry != 0, __LINE__);
    check_eq((uintmax_t)e.shentsize, 64, __LINE__);
    check_eq((uintmax_t)e.phentsize, 56, __LINE__);
    check(e.shnum > 10, __LINE__); /* .text, .data, .bss, .symtab, ... */
    check(e.shstrndx < e.shnum, __LINE__);
    check(e.shoff + (uint64_t)e.shnum * 64u <= len, __LINE__);
    printf("machine %u, type %u, %u sections, %u program headers\n", e.machine, e.type, e.shnum,
           e.phnum);
    free(img);
}

static void test_identification_errors(void) {
    size_t len = 0;
    uint8_t *img = read_self(&len);
    if (!check(img != NULL, __LINE__)) return;
    elf_info_t e = {.type = 0xABCD};
    check_eq((uintmax_t)elf_parse_header(img, 63, &e), (uintmax_t)ELF_TOO_SHORT, __LINE__);
    img[1] = 'X';
    check_eq((uintmax_t)elf_parse_header(img, len, &e), (uintmax_t)ELF_BAD_MAGIC, __LINE__);
    img[1] = 'E';
    img[4] = 1; /* 32-bit class */
    check_eq((uintmax_t)elf_parse_header(img, len, &e), (uintmax_t)ELF_NOT_64, __LINE__);
    img[4] = 2;
    img[5] = 2; /* big-endian */
    check_eq((uintmax_t)elf_parse_header(img, len, &e), (uintmax_t)ELF_NOT_LE, __LINE__);
    check_eq((uintmax_t)e.type, 0xABCD, __LINE__); /* untouched */
    free(img);
}

static void test_table_errors(void) {
    size_t len = 0;
    uint8_t *img = read_self(&len);
    if (!check(img != NULL, __LINE__)) return;
    uint8_t hdr[64];
    memcpy(hdr, img, 64);
    elf_info_t e;
    /* section table runs past the end of a truncated file */
    check_eq((uintmax_t)elf_parse_header(img, len / 2, &e), (uintmax_t)ELF_BAD_TABLE, __LINE__);
    /* wrong entry size */
    put16(img + 58, 40);
    check_eq((uintmax_t)elf_parse_header(img, len, &e), (uintmax_t)ELF_BAD_TABLE, __LINE__);
    memcpy(img, hdr, 64);
    /* string table index out of range */
    put16(img + 62, 0xFFFF);
    check_eq((uintmax_t)elf_parse_header(img, len, &e), (uintmax_t)ELF_BAD_TABLE, __LINE__);
    memcpy(img, hdr, 64);
    /* offset near 2^64: offset + size wraps around */
    for (int i = 0; i < 8; i++) {
        img[40 + i] = 0xFF;
    }
    check_eq((uintmax_t)elf_parse_header(img, len, &e), (uintmax_t)ELF_BAD_TABLE, __LINE__);
    memcpy(img, hdr, 64);
    check_eq((uintmax_t)elf_parse_header(img, len, &e), (uintmax_t)ELF_OK, __LINE__);
    free(img);
}

int main(void) {
    run("parses its own executable", test_parses_its_own_executable);
    run("identification errors", test_identification_errors);
    run("table errors", test_table_errors);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
