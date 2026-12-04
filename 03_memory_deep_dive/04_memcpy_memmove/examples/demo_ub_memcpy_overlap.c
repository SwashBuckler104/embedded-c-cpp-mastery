/*
 * demo_ub_memcpy_overlap.c - DELIBERATE undefined behaviour: memcpy on overlapping buffers
 *
 * memcpy with a source and destination that overlap.
 *
 * ASan intercepts memcpy and reports:
 *   ERROR: AddressSanitizer: memcpy-param-overlap: memory ranges [...) and [...) overlap
 * Without ASan the result depends on the library's copy direction and block
 * size: glibc's memcpy has changed direction between versions, which broke
 * real programs that relied on forward copying.
 *
 * ASan only sees the overlap if memcpy is really CALLED. A small memcpy with
 * a constant length is inlined into a few vector moves and is invisible to
 * the interceptor, so the length here is a run-time value.
 *
 * EMB-EXPECT(asan-ubsan): memcpy-param-overlap
 *
 * Build and run (with the sanitizer that catches it):
 *   gcc -std=c17 -Wall -Wextra -g -O0 -fsanitize=address,undefined demo_ub_memcpy_overlap.c -o demo_ub_memcpy_overlap && ./demo_ub_memcpy_overlap
 */
#include <stdio.h>
#include <string.h>

int main(int argc, char **argv) {
    (void)argv;
    char buf[32] = "abcdefghijklmnopqrstuvwxyz";
    volatile size_t shift = (size_t)argc; /* 1 */
    volatile size_t len = 16;             /* run-time length: forces a library call */
    memcpy(buf + shift, buf, len);        /* UB: ranges overlap */
    printf("%s\n", buf);
    return 0;
}
