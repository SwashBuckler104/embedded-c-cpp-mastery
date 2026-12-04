/*
 * host_sections.c - where each kind of object lives in a running program
 *
 * The GNU linker on Linux defines symbols at the section boundaries (see
 * `man 3 end`). This program compares the address of each object with them:
 *
 *   low addresses   .text    code                       etext: end of .text
 *                   .rodata  const data
 *                   .data    initialised globals        __data_start .. edata
 *                   .bss     zero-initialised globals   __bss_start .. end
 *                   heap     malloc, grows up from somewhere above end
 *        ...
 *   high addresses  stack    locals, grows down
 *
 * An MCU linker script defines the same kind of symbols itself (_sdata,
 * _edata, _sbss, _ebss): see ../arm/cortex_m4.ld.
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g host_sections.c -o host_sections && ./host_sections
 *
 * Then look at the binary with the tools from module 00:
 *   size host_sections
 *   nm -n host_sections | grep -E ' (g_|s_|k_)'
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

/* Defined by the linker, not by any C file. Only their addresses mean anything. */
extern char etext, __data_start, edata, __bss_start, end;

/* .rodata: read-only; in flash on an MCU */
const uint32_t k_table[4] = {1, 2, 3, 4};
/* .data: in RAM, with its initial value stored in the image (flash on an MCU) */
uint32_t g_initialised = 0xC0FFEEu;
/* .bss: in RAM, zeroed at start-up; takes no space in the image */
uint32_t g_zeroed;
/* .bss too: big buffers belong here, not on a small task stack */
static uint8_t s_big_buffer[4096];

/* .text */
static void some_function(void) {}

static uintptr_t addr(const void *p) {
    return (uintptr_t)p;
}

static const char *yes_no(int condition) {
    return condition ? "yes" : "no";
}

int main(void) {
    const uintptr_t text_end = addr(&etext);
    const uintptr_t data_lo = addr(&__data_start);
    const uintptr_t data_hi = addr(&edata);
    const uintptr_t bss_lo = addr(&__bss_start);
    const uintptr_t bss_hi = addr(&end);
    const uintptr_t fn = (uintptr_t)&some_function;

    printf("--- 1. Each object is in the section its declaration says ---\n");
    printf("some_function before etext (.text)?        %s\n", yes_no(fn < text_end));
    printf("k_table between .text and .data (.rodata)? %s\n",
           yes_no(addr(k_table) >= text_end && addr(k_table) < data_lo));
    printf("g_initialised inside .data?                %s\n",
           yes_no(addr(&g_initialised) >= data_lo && addr(&g_initialised) < data_hi));
    printf("g_zeroed inside .bss?                      %s\n",
           yes_no(addr(&g_zeroed) >= bss_lo && addr(&g_zeroed) < bss_hi));
    printf("s_big_buffer inside .bss?                  %s\n",
           yes_no(addr(s_big_buffer) >= bss_lo && addr(s_big_buffer) < bss_hi));

    printf("\n--- 2. The heap and the stack are outside the image ---\n");
    int on_stack = 0;
    void *on_heap = malloc(16);
    if (on_heap == NULL) {
        return 1;
    }
    printf("malloc(16) above the end of .bss? %s  (the heap starts above the image)\n",
           yes_no(addr(on_heap) > bss_hi));
    printf("a local above the end of .bss?    %s  (the stack is near the top)\n",
           yes_no(addr(&on_stack) > bss_hi));

    printf("\n--- 3. The addresses (they change from run to run: ASLR) ---\n");
    printf("%-8s %#18lx  %s\n", ".text", (unsigned long)fn, "some_function");
    printf("%-8s %#18lx  %s\n", ".rodata", (unsigned long)addr(k_table), "k_table");
    printf("%-8s %#18lx  %s\n", ".data", (unsigned long)addr(&g_initialised), "g_initialised");
    printf("%-8s %#18lx  %s\n", ".bss", (unsigned long)addr(&g_zeroed), "g_zeroed");
    printf("%-8s %#18lx  %s\n", "heap", (unsigned long)addr(on_heap), "malloc(16)");
    printf("%-8s %#18lx  %s\n", "stack", (unsigned long)addr(&on_stack), "local int");
    free(on_heap);

    printf("\n--- 4. Start-up has filled .data and zeroed .bss ---\n");
    /* On Linux the loader maps them; on an MCU the reset handler copies .data
     * from flash and clears .bss (exercise 02). */
    printf("g_initialised      = 0x%X  (initial value from the image)\n", (unsigned)g_initialised);
    printf("g_zeroed           = %u  (.bss starts as zero)\n", (unsigned)g_zeroed);
    printf("s_big_buffer[4095] = %u  (all 4096 bytes are zero)\n", (unsigned)s_big_buffer[4095]);
    printf("k_table[3]         = %u\n", (unsigned)k_table[3]);
    return 0;
}
