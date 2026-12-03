/*
 * Exercise 04 - core (30-40 min) - Parse an ELF header
 *
 * Every object file, executable and firmware .elf on Linux and in embedded toolchains is ELF.
 * readelf -h decodes the 64-byte header at the start of the file. Here you write that part
 * yourself, on a byte buffer, the way a bootloader, a flashing tool or a crash-dump analyser
 * would. The checks run your parser on its own executable (/proc/self/exe) and on corrupted
 * copies of it.
 *
 *     typedef struct {
 *         uint16_t type;       // e_type: 1 REL (.o), 2 EXEC, 3 DYN (PIE or .so)
 *         uint16_t machine;    // e_machine: 62 x86-64, 183 AArch64, 40 ARM
 *         uint64_t entry;      // e_entry
 *         uint64_t phoff;      // program header table offset
 *         uint64_t shoff;      // section header table offset
 *         uint16_t phentsize, phnum, shentsize, shnum, shstrndx;
 *     } elf_info_t;
 *
 *     typedef enum {
 *         ELF_OK, ELF_TOO_SHORT, ELF_BAD_MAGIC, ELF_NOT_64, ELF_NOT_LE, ELF_BAD_TABLE
 *     } elf_status_t;
 *
 *     elf_status_t elf_parse_header(const uint8_t *img, size_t len, elf_info_t *out);
 *
 * ELF64 header layout (all fields little-endian for ELFDATA2LSB):
 *
 *      offset  size  field                 offset  size  field
 *      0       4     7F 'E' 'L' 'F'        40      8     e_shoff
 *      4       1     EI_CLASS (2 = 64-bit) 48      4     e_flags
 *      5       1     EI_DATA (1 = LE)      52      2     e_ehsize
 *      16      2     e_type                54      2     e_phentsize (56 for ELF64)
 *      18      2     e_machine             56      2     e_phnum
 *      20      4     e_version             58      2     e_shentsize (64 for ELF64)
 *      24      8     e_entry               60      2     e_shnum
 *      32      8     e_phoff               62      2     e_shstrndx
 *
 * RULES, IN ORDER OF CHECKING
 *   1. Fewer than 64 bytes: ELF_TOO_SHORT. Wrong magic: ELF_BAD_MAGIC. Class isn't 2: ELF_NOT_64.
 *      Data isn't 1: ELF_NOT_LE.
 *   2. ELF_BAD_TABLE if: shnum > 0 and shentsize != 64; phnum > 0 and phentsize != 56; either
 *      table doesn't lie completely inside [0, len); or shnum > 0 and shstrndx >= shnum. All
 *      offset arithmetic must be overflow-safe (the file is untrusted).
 *   3. Fill *out only on ELF_OK.
 *
 * RULES
 *   - Read fields with byte-wise little-endian loads (or memcpy on a little-endian host). Never
 *     cast img + 24 to uint64_t *: that's misaligned and breaks strict aliasing.
 *   - Don't use <elf.h>. The point is to know the layout.
 *
 *   Expected complexity: O(1).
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

/* ===================== YOUR CODE ===================== */

elf_status_t elf_parse_header(const uint8_t *img, size_t len, elf_info_t *out) {
    /* TODO */
    (void)img;
    (void)len;
    (void)out;
    return ELF_TOO_SHORT;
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

/*
 * HINTS (read one at a time)
 *
 * 1. Write static uint16_t le16(const uint8_t *p), le32 and le64, building values from bytes with
 *    shifts. These are the same helpers as in the endianness lesson in module 02.
 *
 * 2. "Table inside the file" without overflow: off <= len && count * entsize <= len - off. count
 *    and entsize are 16-bit, so their product fits easily in 64 bits.
 *
 * 3. Check your work with readelf -h ./exercise: your fields should match the "Type",
 *    "Machine", "Entry point", "Number of section headers" and "Section header string table
 *    index" lines.
 */
