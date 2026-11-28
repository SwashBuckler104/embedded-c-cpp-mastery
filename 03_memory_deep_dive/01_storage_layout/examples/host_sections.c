/*
 * host_sections.c - where each kind of object lives, checked against the
 * section boundary symbols the GNU linker defines on Linux (see `man 3 end`):
 *
 *   etext        first address after the program text
 *   __data_start start of initialised data (.data)
 *   edata        first address after .data
 *   __bss_start  start of zero-initialised data (.bss)
 *   end          first address after .bss (the heap begins somewhere above)
 *
 * On an MCU the linker script defines the equivalent symbols itself
 * (_sdata, _edata, _sbss, _ebss, ...): see ../arm/cortex_m4.ld.
 * Try:  size build/debug/exm_03_storage_layout_host_sections
 *       nm -n build/debug/exm_03_storage_layout_host_sections | grep -i ' g_\| s_\| k_'
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "emb_test.h"

extern char etext, __data_start, edata, __bss_start, end;

const uint32_t k_table[4] = {1, 2, 3, 4};   /* .rodata: read-only, flash on an MCU   */
uint32_t g_initialised = 0xC0FFEEu;         /* .data: RAM, initial value stored in flash */
uint32_t g_zeroed;                          /* .bss: RAM, zeroed by startup code     */
static uint8_t s_big_buffer[4096];          /* .bss: big buffers belong here, not on the stack */

static void some_function(void) {}          /* .text */

static uintptr_t addr(const void *p) { return (uintptr_t)p; }

TEST(objects_are_in_the_expected_sections) {
    const uintptr_t text_end = addr(&etext);
    const uintptr_t data_lo = addr(&__data_start);
    const uintptr_t data_hi = addr(&edata);
    const uintptr_t bss_lo = addr(&__bss_start);
    const uintptr_t bss_hi = addr(&end);

    const uintptr_t fn = (uintptr_t)&some_function;
    CHECK(fn < text_end);                                              /* .text   */
    CHECK(addr(k_table) >= text_end && addr(k_table) < data_lo);      /* .rodata */
    CHECK(addr(&g_initialised) >= data_lo && addr(&g_initialised) < data_hi); /* .data */
    CHECK(addr(&g_zeroed) >= bss_lo && addr(&g_zeroed) < bss_hi);     /* .bss    */
    CHECK(addr(s_big_buffer) >= bss_lo && addr(s_big_buffer) < bss_hi);

    int on_stack = 0;
    void *on_heap = malloc(16);
    REQUIRE(on_heap != NULL);
    CHECK(addr(on_heap) > bss_hi || addr(on_heap) < addr(&etext)); /* not inside the image */
    CHECK(addr(&on_stack) > bss_hi);                               /* stack is far above */

    printf("%-8s %#18lx  %s\n", ".text", (unsigned long)fn, "some_function");
    printf("%-8s %#18lx  %s\n", ".rodata", (unsigned long)addr(k_table), "k_table");
    printf("%-8s %#18lx  %s\n", ".data", (unsigned long)addr(&g_initialised), "g_initialised");
    printf("%-8s %#18lx  %s\n", ".bss", (unsigned long)addr(&g_zeroed), "g_zeroed");
    printf("%-8s %#18lx  %s\n", "heap", (unsigned long)addr(on_heap), "malloc(16)");
    printf("%-8s %#18lx  %s\n", "stack", (unsigned long)addr(&on_stack), "local int");
    free(on_heap);
}

TEST(startup_has_initialised_data_and_bss) {
    /* By the time main() runs, .data holds its initial values and .bss is
     * zero. On Linux the loader maps them; on an MCU the reset handler copies
     * and clears them (exercise 02). */
    CHECK_EQ(g_initialised, 0xC0FFEEu);
    CHECK_EQ(g_zeroed, 0u);
    CHECK_EQ(s_big_buffer[4095], 0u);
    CHECK_EQ(k_table[3], 4u);
}
