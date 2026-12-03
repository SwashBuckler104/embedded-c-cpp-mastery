/*
 * Solution 03 - Check a firmware image against its flash and RAM budget
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    uint32_t origin, length;
} mem_region_t;
typedef struct {
    uint32_t flash_used, ram_used;
    bool flash_ok, ram_ok;
    unsigned sections;
} budget_t;

/* ===================== SOLUTION ===================== */

static bool in_region(uint32_t addr, uint32_t size, mem_region_t r) {
    /* Overflow-safe: no origin + length that could wrap past 2^32. */
    return addr >= r.origin && addr - r.origin < r.length && size <= r.length - (addr - r.origin);
}

static bool is_data_section(const char *name) {
    return strcmp(name, ".data") == 0 || strncmp(name, ".data.", 6) == 0;
}

bool size_budget(const char *text, mem_region_t flash, mem_region_t ram, budget_t *out) {
    budget_t b = {0};
    bool seen_header = false;
    bool seen_total = false;
    const char *p = text;
    while (*p != '\0' && !seen_total) {
        const char *nl = strchr(p, '\n');
        size_t len = nl != NULL ? (size_t)(nl - p) : strlen(p);
        char line[128];
        if (len >= sizeof line) {
            return false;
        }
        memcpy(line, p, len);
        line[len] = '\0';
        p = nl != NULL ? nl + 1 : p + len;

        if (!seen_header) {
            seen_header = strncmp(line, "section", 7) == 0;
            continue;
        }
        if (strncmp(line, "Total", 5) == 0) {
            seen_total = true;
            continue;
        }
        char name[64];
        unsigned long size = 0, addr = 0;
        char extra;
        if (sscanf(line, "%63s %lu %lu %c", name, &size, &addr, &extra) != 3 ||
            size > UINT32_MAX || addr > UINT32_MAX) {
            return false;
        }
        if (addr == 0) {
            continue; /* not loaded on the target */
        }
        b.sections++;
        uint32_t s = (uint32_t)size, a = (uint32_t)addr;
        if (in_region(a, s, flash)) {
            b.flash_used += s;
        } else if (in_region(a, s, ram)) {
            b.ram_used += s;
            if (is_data_section(name)) {
                b.flash_used += s; /* initial values live in flash (the load image) */
            }
        } else {
            return false; /* allocated outside every region: linker script problem */
        }
    }
    if (!seen_header || !seen_total) {
        return false;
    }
    b.flash_ok = b.flash_used <= flash.length;
    b.ram_ok = b.ram_used <= ram.length;
    *out = b;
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

/* Real output of arm-none-eabi-size -A for this repository's Cortex-M4 example. */
static const char kCm4[] =
    "build/arm-cross/03_memory_deep_dive/01_storage_layout/arm/storage_layout_cm4.elf  :\n"
    "section             size        addr\n"
    ".isr_vector           64   134217728\n"
    ".text                196   134217792\n"
    ".rodata               16   134217988\n"
    ".data                  4   536870912\n"
    ".bss                 516   536870916\n"
    ".noinit                4   536871432\n"
    "._user_heap_stack   4100   536871436\n"
    ".debug_info          852           0\n"
    ".debug_abbrev        489           0\n"
    ".comment              77           0\n"
    ".ARM.attributes       52           0\n"
    "Total               8335\n"
    "\n\n";

static const mem_region_t kFlash = {0x08000000u, 512u * 1024u};
static const mem_region_t kRam = {0x20000000u, 128u * 1024u};

static void test_real_cortex_m4_image(void) {
    budget_t b;
    if (!check(size_budget(kCm4, kFlash, kRam, &b), __LINE__)) return;
    /* 280: .data is counted in flash too, because its initial values are stored there */
    check_eq((uintmax_t)b.flash_used, (uintmax_t)(64 + 196 + 16 + 4), __LINE__);
    check_eq((uintmax_t)b.ram_used, (uintmax_t)(4 + 516 + 4 + 4100), __LINE__); /* 4624 */
    check(b.flash_ok, __LINE__);
    check(b.ram_ok, __LINE__);
    check_eq((uintmax_t)b.sections, 7, __LINE__);
}

static void test_over_budget(void) {
    budget_t b;
    const mem_region_t small_flash = {0x08000000u, 279u};
    const mem_region_t exact_ram = {0x20000000u, 4624u};
    if (!check(size_budget(kCm4, small_flash, exact_ram, &b), __LINE__)) return;
    check(!b.flash_ok, __LINE__);
    check(b.ram_ok, __LINE__); /* exactly full is still OK */
}

static void test_data_subsections_and_high_addresses(void) {
    static const char kText[] =
        "fw.elf  :\n"
        "section    size        addr\n"
        ".text      1000  4294901760\n" /* 0xFFFF0000: region at the very top */
        ".data.fast   16  536870912\n"
        ".database    32  536870928\n" /* not a .data section: RAM only */
        "Total      1048\n";
    budget_t b;
    const mem_region_t top_flash = {0xFFFF0000u, 0x10000u};
    if (!check(size_budget(kText, top_flash, kRam, &b), __LINE__)) return;
    check_eq((uintmax_t)b.flash_used, (uintmax_t)(1000 + 16), __LINE__);
    check_eq((uintmax_t)b.ram_used, (uintmax_t)(16 + 32), __LINE__);
}

static void test_malformed_inputs_rejected(void) {
    budget_t b = {.flash_used = 12345};
    check(!size_budget("", kFlash, kRam, &b), __LINE__);
    const char *no_header = ".text 10 134217728\nTotal 10\n";
    const char *no_total = "section size addr\n.text 10 134217728\n";
    const char *bad_number = "section size addr\n.text ten 134217728\nTotal 10\n";
    const char *outside_regions = "section size addr\n.text 10 4096\nTotal 10\n";
    check(!size_budget(no_header, kFlash, kRam, &b), __LINE__);
    check(!size_budget(no_total, kFlash, kRam, &b), __LINE__);
    check(!size_budget(bad_number, kFlash, kRam, &b), __LINE__);
    check(!size_budget(outside_regions, kFlash, kRam, &b), __LINE__);
    check_eq((uintmax_t)b.flash_used, 12345, __LINE__); /* untouched */
}

static void test_section_straddling_the_region_end_rejected(void) {
    static const char kText[] =
        "section size addr\n"
        ".text 600 134217728\n"
        "Total 600\n";
    budget_t b;
    check(!size_budget(kText, (mem_region_t){0x08000000u, 512u}, kRam, &b), __LINE__);
}

int main(void) {
    run("real cortex m4 image", test_real_cortex_m4_image);
    run("over budget", test_over_budget);
    run("data subsections and high addresses", test_data_subsections_and_high_addresses);
    run("malformed inputs rejected", test_malformed_inputs_rejected);
    run("section past the region end rejected", test_section_straddling_the_region_end_rejected);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
