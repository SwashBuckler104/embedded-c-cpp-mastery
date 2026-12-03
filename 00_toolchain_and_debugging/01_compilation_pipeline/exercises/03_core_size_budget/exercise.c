/*
 * Exercise 03 - core (30-40 min) - Check a firmware image against its flash and RAM budget
 *
 * Every embedded CI pipeline should fail the build when the image no longer fits, or when RAM
 * headroom drops below a margin. The raw data comes from arm-none-eabi-size -A firmware.elf
 * (System V format), here from this repository's own Cortex-M4 example
 * (03_memory_deep_dive/01_storage_layout/arm):
 *
 *     build/arm-cross/.../storage_layout_cm4.elf  :
 *     section             size        addr
 *     .isr_vector           64   134217728
 *     .text                196   134217792
 *     .rodata               16   134217988
 *     .data                  4   536870912
 *     .bss                 516   536870916
 *     .noinit                4   536871432
 *     ._user_heap_stack   4100   536871436
 *     .debug_info          852           0
 *     .comment              77           0
 *     .ARM.attributes       52           0
 *     Total               8335
 *
 *     typedef struct { uint32_t origin, length; } mem_region_t;
 *     typedef struct {
 *         uint32_t flash_used, ram_used;   // bytes
 *         bool     flash_ok, ram_ok;       // used <= length
 *         unsigned sections;               // allocated sections counted (addr != 0)
 *     } budget_t;
 *
 *     bool size_budget(const char *size_a_output, mem_region_t flash, mem_region_t ram,
 *                      budget_t *out);
 *
 * RULES
 *   - Skip everything up to and including the header line, which starts with section. Stop at the
 *     line starting with Total. Each line in between is name size addr (decimal numbers,
 *     separated by spaces).
 *   - addr == 0 means "not loaded on the target" (debug info, comments): ignore it.
 *   - A section whose address lies in the flash region counts towards flash_used. One in the RAM
 *     region counts towards ram_used.
 *   - A section in RAM whose name is .data or starts with .data. also counts towards flash: its
 *     initial values are stored in flash and copied to RAM at reset.
 *   - Return false, leaving *out untouched, if there's no header, no Total line, a malformed
 *     line, or an allocated section that lies in neither region (a linker-script mistake worth
 *     failing the build for).
 *   - Watch for overflow: a region near the top of the 32-bit address space must still work. Use
 *     addr - origin < length rather than addr < origin + length.
 *
 *   Expected complexity: O(length of the text).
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

/* ===================== YOUR CODE ===================== */

bool size_budget(const char *size_a_output, mem_region_t flash, mem_region_t ram, budget_t *out) {
    /* TODO */
    (void)size_a_output;
    (void)flash;
    (void)ram;
    (void)out;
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

/*
 * HINTS (read one at a time)
 *
 * 1. Walk the text line by line with a pointer, finding each '\n' with strchr. Don't modify the
 *    input (it's const).
 *
 * 2. strtoul parses a number and tells you where it stopped. Check that it consumed at least one
 *    digit, and that the value fits in uint32_t.
 *
 * 3. Copy each line into a small local buffer (bounded by its length) before parsing, so sscanf or
 *    strtoul can't read into the next line. sscanf(line, "%63s %lu %lu", ...) is acceptable on a
 *    host tool.
 */
