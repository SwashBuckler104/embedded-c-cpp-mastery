# Examples: memory-mapped I/O

Each file is one small program. Read the code first, guess what it will print, then build
and run it from this folder.

| File | What it shows |
|---|---|
| [bitband.c](bitband.c) | Cortex-M3/M4 bit-banding: one alias word per bit, for atomic bit writes |
| [mmio_accessors.c](mmio_accessors.c) | Testing a driver on a PC by routing register access through two functions |
| [register_map.c](register_map.c) | A peripheral's registers as a C struct, the way CMSIS headers do it |

## Build and run

```sh
gcc -std=c17 -Wall -Wextra -g bitband.c -o bitband && ./bitband
gcc -std=c17 -Wall -Wextra -g mmio_accessors.c -o mmio_accessors && ./mmio_accessors
gcc -std=c17 -Wall -Wextra -g register_map.c -o register_map && ./register_map
```

Each file ends with an "Expected output" comment: what it prints on a 64-bit Linux PC. On a
32-bit microcontroller (Cortex-M), pointers and `long` are 4 bytes, so sizes can differ.
