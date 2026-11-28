#include <string.h>

#include "api.h"
#include "emb_test.h"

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

TEST(real_cortex_m4_image) {
    budget_t b;
    REQUIRE(size_budget(kCm4, kFlash, kRam, &b));
    CHECK_EQ(b.flash_used, 64 + 196 + 16 + 4); /* 280: .data counted in flash too */
    CHECK_EQ(b.ram_used, 4 + 516 + 4 + 4100);  /* 4624 */
    CHECK(b.flash_ok);
    CHECK(b.ram_ok);
    CHECK_EQ(b.sections, 7);
}

TEST(over_budget) {
    budget_t b;
    REQUIRE(size_budget(kCm4, (mem_region_t){0x08000000u, 279u}, (mem_region_t){0x20000000u, 4624u},
                        &b));
    CHECK(!b.flash_ok);
    CHECK(b.ram_ok); /* exactly full is still OK */
}

TEST(data_subsections_and_high_addresses) {
    static const char kText[] =
        "fw.elf  :\n"
        "section    size        addr\n"
        ".text      1000  4294901760\n" /* 0xFFFF0000: region at the very top */
        ".data.fast   16  536870912\n"
        ".database    32  536870928\n" /* not a .data section: RAM only */
        "Total      1048\n";
    budget_t b;
    REQUIRE(size_budget(kText, (mem_region_t){0xFFFF0000u, 0x10000u}, kRam, &b));
    CHECK_EQ(b.flash_used, 1000 + 16);
    CHECK_EQ(b.ram_used, 16 + 32);
}

TEST(malformed_inputs_rejected) {
    budget_t b = {.flash_used = 12345};
    CHECK(!size_budget("", kFlash, kRam, &b));
    CHECK(!size_budget(".text 10 134217728\nTotal 10\n", kFlash, kRam, &b)); /* no header */
    CHECK(!size_budget("section size addr\n.text 10 134217728\n", kFlash, kRam, &b)); /* no Total */
    CHECK(!size_budget("section size addr\n.text ten 134217728\nTotal 10\n", kFlash, kRam, &b));
    CHECK(!size_budget("section size addr\n.text 10 4096\nTotal 10\n", kFlash, kRam, &b));
    CHECK_EQ(b.flash_used, 12345); /* untouched */
}

TEST(section_straddling_the_region_end_rejected) {
    static const char kText[] =
        "section size addr\n"
        ".text 600 134217728\n"
        "Total 600\n";
    budget_t b;
    CHECK(!size_budget(kText, (mem_region_t){0x08000000u, 512u}, kRam, &b));
}
