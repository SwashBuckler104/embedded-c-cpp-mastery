# Examples: `memcpy`, `memmove`, `memset` and the string functions

Each file is one small program. Read the code first, guess what it will print, then build
and run it from this folder.

| File | What it shows |
|---|---|
| [overlap_demo.c](overlap_demo.c) | memcpy needs separate buffers; memmove handles any overlap |
| [word_copy_walkthrough.c](word_copy_walkthrough.c) | How a fast memcpy splits a copy into prologue, words and tail |

## Build and run

```sh
gcc -std=c17 -Wall -Wextra -g overlap_demo.c -o overlap_demo && ./overlap_demo
gcc -std=c17 -Wall -Wextra -g word_copy_walkthrough.c -o word_copy_walkthrough && ./word_copy_walkthrough
```

## Deliberate bugs

The `demo_ub_*` files contain a bug on purpose. Build them with the sanitizer flags shown
and read the report the program stops with.

| File | The bug |
|---|---|
| [demo_ub_memcpy_overlap.c](demo_ub_memcpy_overlap.c) | memcpy on overlapping buffers |

```sh
gcc -std=c17 -Wall -Wextra -g -O0 -fsanitize=address,undefined demo_ub_memcpy_overlap.c -o demo_ub_memcpy_overlap && ./demo_ub_memcpy_overlap
```

Each file ends with an "Expected output" comment: what it prints on a 64-bit Linux PC. On a
32-bit microcontroller (Cortex-M), pointers and `long` are 4 bytes, so sizes can differ.
