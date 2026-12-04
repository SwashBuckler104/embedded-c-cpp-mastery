# Examples: memory bugs workshop

Each file is one small program. Read the code first, guess what it will print, then build
and run it from this folder.

| File | What it shows |
|---|---|
| [debug_heap.c](debug_heap.c) | Catching memory bugs without ASan: headers, canaries and fill patterns |

## Build and run

```sh
gcc -std=c17 -Wall -Wextra -g debug_heap.c -o debug_heap && ./debug_heap
```

## Deliberate bugs

The `demo_ub_*` files contain a bug on purpose. Build them with the sanitizer flags shown
and read the report the program stops with.

| File | The bug |
|---|---|
| [demo_ub_use_after_realloc.c](demo_ub_use_after_realloc.c) | A pointer kept across realloc |

```sh
gcc -std=c17 -Wall -Wextra -g -O0 -fsanitize=address,undefined demo_ub_use_after_realloc.c -o demo_ub_use_after_realloc && ./demo_ub_use_after_realloc
```

Each file ends with an "Expected output" comment: what it prints on a 64-bit Linux PC. On a
32-bit microcontroller (Cortex-M), pointers and `long` are 4 bytes, so sizes can differ.
