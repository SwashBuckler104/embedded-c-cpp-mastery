/*
 * glibc_malloc_probe.c - what a general-purpose malloc really gives you for a request
 *
 * Measured on glibc (x86-64 Linux):
 *   - every chunk carries a size header (8 bytes on 64-bit)
 *   - chunks are 16-byte aligned, with a 32-byte minimum (24 usable bytes)
 *   - malloc_usable_size() reports the rounded-up usable size
 *
 *   [ size header 8 ][ your bytes ... rounded up ][ next chunk's header ...
 *                    ^ the pointer malloc returns (16-byte aligned)
 *
 * The numbers are glibc-specific (an ASan build uses ASan's own allocator and
 * prints different ones). The lesson: a request of n bytes always costs more
 * than n, and how much more depends on the allocator.
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g glibc_malloc_probe.c -o glibc_malloc_probe && ./glibc_malloc_probe
 */
#include <malloc.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

int main(void) {
    printf("--- 1. The usable size is rounded up, and every block is aligned ---\n");
    const size_t requests[] = {1, 8, 24, 25, 100, 1000};
    for (size_t i = 0; i < sizeof requests / sizeof requests[0]; i++) {
        void *p = malloc(requests[i]);
        if (p == NULL) {
            return 1;
        }
        const size_t usable = malloc_usable_size(p);
        printf("malloc(%4zu) -> usable %4zu, address %% 16 = %u\n", requests[i], usable,
               (unsigned)((uintptr_t)p % 16u));
        free(p);
    }
    printf("(glibc: 1, 8 and 24 all get 24 usable bytes; 25 gets 40; and so on)\n");
    return 0;
}
