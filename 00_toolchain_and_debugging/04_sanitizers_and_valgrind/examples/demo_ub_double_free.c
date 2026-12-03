/*
 * demo_ub_double_free.c - DELIBERATE undefined behaviour: freeing a block twice
 * Freeing the same block twice corrupts the allocator's free lists; the
 * crash, if any, comes much later in an unrelated malloc. ASan keeps freed
 * blocks in quarantine and reports the second free immediately:
 *
 *   ERROR: AddressSanitizer: attempting double-free on 0x... in thread T0:
 *       #1 ... in release_buffer demo_ub_double_free.c
 *   freed by thread T0 here: ...
 *   previously allocated by thread T0 here: ...
 *
 * glibc alone often catches simple cases too ("free(): double free detected
 * in tcache 2"), but not all of them.
 *
 * Built at -O0 (marker below): at -O2 the compiler may delete an allocation
 * whose result is never used, or merge stack slots, and then there is no bug
 * left at run time for the sanitizer to see. That is legal, and it is why a
 * sanitizer run never proves the absence of a bug in other builds.
 * EMB-EXTRA-FLAGS: -O0
 *
 * EMB-EXPECT(asan-ubsan): attempting double-free
 *
 * Build and run (with the sanitizer that catches it):
 *   gcc -std=c17 -Wall -Wextra -g -O0 -fsanitize=address,undefined demo_ub_double_free.c -o demo_ub_double_free && ./demo_ub_double_free
 */
#include <stdio.h>
#include <stdlib.h>

typedef struct {
    unsigned char *data;
} buffer_t;

static void release_buffer(buffer_t *b) {
    free(b->data); /* forgot: b->data = NULL; */
}

int main(void) {
    buffer_t rx = {malloc(64)};
    release_buffer(&rx); /* normal shutdown path */
    release_buffer(&rx); /* error path runs the cleanup again */
    puts("not reached under ASan");
    return 0;
}
