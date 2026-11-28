/*
 * where_things_live.c - after linking, every object sits in a section of
 * the executable. On Linux the default linker script defines symbols at the
 * section boundaries (see `man 3 end`):
 *
 *   __executable_start   .text ... etext   .rodata ...   .data ... edata   .bss ... end
 *
 * Their ADDRESSES are the boundaries (they have no storage of their own).
 * The same idea, with different names (_sdata, _edata, _sbss, _ebss), is what
 * a Cortex-M startup file uses to copy .data and zero .bss: see
 * 03_memory_deep_dive/01_storage_layout.
 */
#include <stdint.h>
#include <stdio.h>

#include "emb_test.h"

extern char __executable_start, etext, edata, end;

int g_initialised = 42; /* .data */
int g_zeroed;           /* .bss */
const int g_constant = 7; /* .rodata */

static int code_marker(void) { return 1; }

static int in_range(const void *p, const void *lo, const void *hi) {
    uintptr_t a = (uintptr_t)p;
    return a >= (uintptr_t)lo && a < (uintptr_t)hi;
}

TEST(objects_sit_in_their_sections) {
    printf("text   %p .. %p\n", (void *)&__executable_start, (void *)&etext);
    printf("data   .. %p\n", (void *)&edata);
    printf("bss    .. %p\n", (void *)&end);
    printf("&g_initialised %p  &g_zeroed %p  &g_constant %p\n", (void *)&g_initialised,
           (void *)&g_zeroed, (const void *)&g_constant);

    CHECK(in_range((const void *)(uintptr_t)code_marker, &__executable_start, &etext));
    CHECK(in_range(&g_constant, &etext, &edata)); /* read-only data follows the code */
    CHECK(in_range(&g_initialised, &etext, &edata));
    CHECK(in_range(&g_zeroed, &edata, &end)); /* .bss is after the end of .data */
    CHECK((uintptr_t)&g_constant < (uintptr_t)&g_initialised); /* rodata below data */
    CHECK_EQ(code_marker() + g_initialised + g_zeroed + g_constant, 50);
}
