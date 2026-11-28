# 02 · Warm-up · Read an AddressSanitizer report

**Type:** quiz · **Time:** 10 min

Sanitizer reports look intimidating, but they're very regular. Here is a real report from
GCC 11 for the program below, built with `gcc -g -O0 -fsanitize=address frames.c` (paths
shortened):

```c
 1  #include <stdint.h>
 2  #include <stdlib.h>
 3  #include <string.h>
 4
 5  typedef struct { uint16_t id; uint8_t len; uint8_t data[8]; } frame_t;
 6
 7  static frame_t *frame_new(uint16_t id) {
 8      frame_t *f = malloc(sizeof *f);
 9      f->id = id;
10      f->len = 0;
11      return f;
12  }
13
14  static void frame_append(frame_t *f, const uint8_t *src, size_t n) {
15      memcpy(f->data + f->len, src, n);
16      f->len = (uint8_t)(f->len + n);
17  }
18
19  int main(void) {
20      const uint8_t chunk[6] = {1, 2, 3, 4, 5, 6};
21      frame_t *f = frame_new(0x123);
22      frame_append(f, chunk, 6);
23      frame_append(f, chunk, 6);
24      free(f);
25      return 0;
26  }
```

```
==PID==ERROR: AddressSanitizer: heap-buffer-overflow on address 0x50200000001c at pc 0x7ffff743a2c3 ...
WRITE of size 6 at 0x50200000001c thread T0
    #0 0x7ffff743a2c2 in __interceptor_memcpy .../sanitizer_common_interceptors.inc:827
    #1 0x5555555553aa in frame_append frames.c:15
    #2 0x555555555503 in main frames.c:23
    ...
0x50200000001c is located 0 bytes to the right of 12-byte region [0x502000000010,0x50200000001c)
allocated by thread T0 here:
    #0 0x7ffff74b4887 in __interceptor_malloc .../asan_malloc_linux.cpp:145
    #1 0x5555555552a4 in frame_new frames.c:8
    #2 0x5555555554c6 in main frames.c:21

SUMMARY: AddressSanitizer: heap-buffer-overflow ... in __interceptor_memcpy
Shadow bytes around the buggy address:
=>0x0a047fff8000: fa fa 00[04]fa fa fa fa fa fa fa fa fa fa fa fa
Shadow byte legend (one shadow byte represents 8 application bytes):
  Addressable: 00   Partially addressable: 01 02 03 04 05 06 07   Heap left redzone: fa
```

Answer these, one per line in [`answer.txt`](answer.txt):

```
kind <the error kind after "AddressSanitizer:">
access <read|write>
size <bytes in the faulting access>
function <your function containing the faulting line, not the interceptor>
line <its line number>
caller_line <the line in main that made the call>
region <size of the allocated block in bytes>
offset <how many bytes into the block the first invalid byte is>
shadow <how many of the 8 bytes in the faulting granule are addressable>
```

<details><summary>Hint 1</summary>

Frame `#0` is often inside the sanitizer's interceptor for a libc function (`memcpy`). The first
frame in *your* code is the line to fix.
</details>
<details><summary>Hint 2</summary>

`frame_t` is 2 + 1 + 8 = 11 bytes, plus 1 byte of tail padding for `uint16_t` alignment: 12. The
second append writes bytes 9 to 14 of a 12-byte block.
</details>
<details><summary>Hint 3</summary>

ASan's shadow memory has one byte per 8 application bytes. `00` means all 8 are addressable, `04`
means only the first 4, and `fa` is a redzone. The faulting granule is the one in brackets.
</details>
