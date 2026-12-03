/*
 * demo_ub_missing_terminator.c - DELIBERATE undefined behaviour: strlen on a non-string
 * A char array without a '\0' is not a string. strlen keeps reading past the
 * end of the array until it happens to find a zero byte somewhere.
 *
 * Under ASan this prints:
 *   ERROR: AddressSanitizer: stack-buffer-overflow ... READ of size ...
 * Without ASan it usually returns a random length (or crashes much later).
 *
 * EMB-EXPECT(asan-ubsan): AddressSanitizer: stack-buffer-overflow
 *
 * Build and run (with the sanitizer that catches it):
 *   gcc -std=c17 -Wall -Wextra -g -O0 -fsanitize=address,undefined demo_ub_missing_terminator.c -o demo_ub_missing_terminator && ./demo_ub_missing_terminator
 */
#include <stdio.h>
#include <string.h>

static size_t field_length(const char *field) { return strlen(field); }

int main(void) {
    char id[4];
    memcpy(id, "GPGGA", sizeof id); /* copies "GPGG", no room for '\0' */
    size_t n = field_length(id);    /* UB: reads past id[3] */
    printf("length = %zu\n", n);
    return 0;
}
