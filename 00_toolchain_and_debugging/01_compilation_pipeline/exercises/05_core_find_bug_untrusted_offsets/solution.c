/*
 * Solution 05 - Find the bug: trusting offsets from an untrusted file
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

/* ===================== SOLUTION ===================== */

static uint16_t le16(const uint8_t *p) { return (uint16_t)(p[0] | (unsigned)p[1] << 8); }
static uint32_t le32(const uint8_t *p) {
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}
static uint64_t le64(const uint8_t *p) { return (uint64_t)le32(p) | (uint64_t)le32(p + 4) << 32; }

/* The header checks from exercise 04, condensed: on success the section
 * header table [shoff, shoff + shnum * 64) is inside the image. */
static bool section_table(const uint8_t *img, size_t len, uint64_t *shoff, uint16_t *shnum,
                          uint16_t *shstrndx) {
    if (len < 64 || memcmp(img, "\x7F" "ELF", 4) != 0 || img[4] != 2 || img[5] != 1) {
        return false;
    }
    *shoff = le64(img + 40);
    *shnum = le16(img + 60);
    *shstrndx = le16(img + 62);
    return le16(img + 58) == 64 && *shoff <= len && (uint64_t)*shnum * 64u <= len - *shoff &&
           *shstrndx < *shnum;
}

const char *elf_section_name(const uint8_t *img, size_t len, uint16_t index) {
    uint64_t shoff;
    uint16_t shnum, shstrndx;
    if (!section_table(img, len, &shoff, &shnum, &shstrndx) || index >= shnum) {
        return NULL;
    }
    const uint8_t *strtab_hdr = img + shoff + (uint64_t)shstrndx * 64u;
    const uint8_t *sec_hdr = img + shoff + (uint64_t)index * 64u;
    uint64_t strtab_off = le64(strtab_hdr + 24);
    uint64_t strtab_size = le64(strtab_hdr + 32);
    uint32_t name_off = le32(sec_hdr + 0);
    /* Bug was: all three values came from the file and were used unchecked.
     * 1. the string table must lie inside the image (overflow-safe) */
    if (strtab_off > len || strtab_size > len - strtab_off) {
        return NULL;
    }
    /* 2. the name must start inside the string table */
    if (name_off >= strtab_size) {
        return NULL;
    }
    /* 3. and be terminated inside it */
    const uint8_t *name = img + strtab_off + name_off;
    if (memchr(name, '\0', (size_t)(strtab_size - name_off)) == NULL) {
        return NULL;
    }
    return (const char *)name;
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

static int check_str(const char *got, const char *want, int line) {
    if (got == NULL || want == NULL || strcmp(got, want) != 0) {
        printf("      line %d: got \"%s\", expected \"%s\"\n", line, got ? got : "(null)",
               want ? want : "(null)");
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

/* Read this program's own executable into an exact-size heap buffer, so ASan
 * flags any read past its end. */
static uint8_t *read_self(size_t *len) {
    FILE *f = fopen("/proc/self/exe", "rb");
    if (f == NULL) {
        return NULL;
    }
    if (fseek(f, 0, SEEK_END) != 0) {
        fclose(f);
        return NULL;
    }
    long size = ftell(f);
    rewind(f);
    uint8_t *buf = size > 0 ? malloc((size_t)size) : NULL;
    if (buf != NULL && fread(buf, 1, (size_t)size, f) != (size_t)size) {
        free(buf);
        buf = NULL;
    }
    fclose(f);
    *len = (size_t)size;
    return buf;
}

static uint64_t rd64(const uint8_t *p) {
    uint64_t v = 0;
    for (int i = 7; i >= 0; i--) {
        v = v << 8 | p[i];
    }
    return v;
}
static void wr32(uint8_t *p, uint32_t v) {
    for (int i = 0; i < 4; i++) {
        p[i] = (uint8_t)(v >> (8 * i));
    }
}
static void wr64(uint8_t *p, uint64_t v) {
    for (int i = 0; i < 8; i++) {
        p[i] = (uint8_t)(v >> (8 * i));
    }
}
static uint16_t rd16(const uint8_t *p) { return (uint16_t)(p[0] | (unsigned)p[1] << 8); }
static uint8_t *section_header(uint8_t *img, uint16_t index) {
    return img + rd64(img + 40) + (uint64_t)index * 64u;
}

static void test_names_of_a_real_executable(void) {
    size_t len = 0;
    uint8_t *img = read_self(&len);
    if (!check(img != NULL, __LINE__)) return;
    uint16_t shnum = rd16(img + 60);
    int found_text = 0, found_bss = 0;
    for (uint16_t i = 0; i < shnum; i++) {
        const char *n = elf_section_name(img, len, i);
        if (!check(n != NULL, __LINE__)) return;
        found_text += strcmp(n, ".text") == 0;
        found_bss += strcmp(n, ".bss") == 0;
    }
    check_eq((uintmax_t)found_text, 1, __LINE__);
    check_eq((uintmax_t)found_bss, 1, __LINE__);
    check_str(elf_section_name(img, len, 0), "", __LINE__); /* section 0 is the null section */
    check(elf_section_name(img, len, shnum) == NULL, __LINE__);
    free(img);
}

static void test_string_table_outside_the_file(void) {
    size_t len = 0;
    uint8_t *img = read_self(&len);
    if (!check(img != NULL, __LINE__)) return;
    uint8_t *strtab = section_header(img, rd16(img + 62));
    wr64(strtab + 24, (uint64_t)len + 4096u); /* sh_offset past the end */
    check(elf_section_name(img, len, 1) == NULL, __LINE__);
    wr64(strtab + 24, UINT64_MAX - 8u); /* offset + size wraps around */
    check(elf_section_name(img, len, 1) == NULL, __LINE__);
    free(img);
}

static void test_name_offset_outside_the_string_table(void) {
    size_t len = 0;
    uint8_t *img = read_self(&len);
    if (!check(img != NULL, __LINE__)) return;
    uint8_t *strtab = section_header(img, rd16(img + 62));
    uint64_t size = rd64(strtab + 32);
    wr32(section_header(img, 1), (uint32_t)size); /* first byte past the table */
    check(elf_section_name(img, len, 1) == NULL, __LINE__);
    wr32(section_header(img, 1), 0xFFFFFFF0u);
    check(elf_section_name(img, len, 1) == NULL, __LINE__);
    free(img);
}

static void test_name_not_terminated_inside_the_table(void) {
    size_t len = 0;
    uint8_t *img = read_self(&len);
    if (!check(img != NULL, __LINE__)) return;
    uint16_t shstrndx = rd16(img + 62);
    uint8_t *strtab = section_header(img, shstrndx);
    uint64_t off = rd64(strtab + 24);
    uint32_t name1 = 0;
    for (int i = 3; i >= 0; i--) {
        name1 = name1 << 8 | section_header(img, 1)[i];
    }
    size_t n = strlen((const char *)img + off + name1);
    if (!check(n > 1, __LINE__)) return;
    /* Shrink the table so it ends in the middle of section 1's name. */
    wr64(strtab + 32, (uint64_t)name1 + 1u);
    check(elf_section_name(img, len, 1) == NULL, __LINE__);
    free(img);
}

int main(void) {
    run("names of a real executable", test_names_of_a_real_executable);
    run("string table outside the file", test_string_table_outside_the_file);
    run("name offset outside the string table", test_name_offset_outside_the_string_table);
    run("name not terminated inside the table", test_name_not_terminated_inside_the_table);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
