# Examples: caches for the programmer

Each file is one small program. Read the code first, guess what it will print, then build
and run it from this folder.

| File | What it shows |
|---|---|
| [layout_for_caches.c](layout_for_caches.c) | Laying out data around cache lines: false sharing and DMA buffers |
| [locality_model.c](locality_model.c) | locality, counted: access patterns run through a cache model |

## Build and run

```sh
gcc -std=c17 -Wall -Wextra -g layout_for_caches.c -o layout_for_caches && ./layout_for_caches
gcc -std=c17 -Wall -Wextra -g locality_model.c -o locality_model && ./locality_model
```

Each file ends with an "Expected output" comment: what it prints on a 64-bit Linux PC. On a
32-bit microcontroller (Cortex-M), pointers and `long` are 4 bytes, so sizes can differ.
