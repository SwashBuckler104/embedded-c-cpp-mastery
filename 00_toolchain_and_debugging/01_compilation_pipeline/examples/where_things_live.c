/*
 * where_things_live.c - after linking, every global sits in a section
 *
 * The linker groups objects into sections: code in .text, constants in
 * .rodata, initialised globals in .data, zero-initialised globals in .bss.
 * On Linux the default linker script also defines symbols at the section
 * boundaries (see `man 3 end`):
 *
 *   __executable_start  .text ... etext  .rodata ...  .data ... edata  .bss ... end
 *
 * Their ADDRESSES are the boundaries (they have no storage of their own).
 * A Cortex-M startup file uses the same idea, with other names (_sdata,
 * _edata, _sbss, _ebss), to copy .data from flash and zero .bss at reset.
 * See 03_memory_deep_dive/01_storage_layout.
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g where_things_live.c -o where_things_live && ./where_things_live
 *
 * Then look at the sections yourself:
 *   size where_things_live                 text / data / bss totals
 *   nm where_things_live | grep g_         T/R/D/B letters show the section
 */
#include <stdint.h>
#include <stdio.h>

extern char __executable_start, etext, edata, end;

int g_initialised = 42;   /* .data   */
int g_zeroed;             /* .bss    */
const int g_constant = 7; /* .rodata */

static int code_marker(void) { return 1; } /* .text */

/* Is address p inside [lo, hi)? Compared as integers: the boundaries are
 * different objects, so comparing the pointers directly with < would be UB. */
static const char *inside(const void *p, const void *lo, const void *hi) {
    const uintptr_t a = (uintptr_t)p;
    return (a >= (uintptr_t)lo && a < (uintptr_t)hi) ? "yes" : "no";
}

int main(void) {
    printf("--- 1. Section boundaries (addresses change from run to run) ---\n");
    printf("  text   %p .. %p\n", (void *)&__executable_start, (void *)&etext);
    printf("  data   .. %p\n", (void *)&edata);
    printf("  bss    .. %p\n", (void *)&end);

    printf("\n--- 2. Which section is each object in? ---\n");
    printf("code_marker   in text   (start .. etext)? %s\n",
           inside((const void *)(uintptr_t)code_marker, &__executable_start, &etext));
    printf("g_constant    in rodata (etext .. edata)? %s\n",
           inside(&g_constant, &etext, &edata));
    printf("g_initialised in data   (etext .. edata)? %s\n",
           inside(&g_initialised, &etext, &edata));
    printf("g_zeroed      in bss    (edata .. end)?   %s\n", inside(&g_zeroed, &edata, &end));
    printf("rodata comes before data?                 %s\n",
           (uintptr_t)&g_constant < (uintptr_t)&g_initialised ? "yes" : "no");
    return 0;
}
