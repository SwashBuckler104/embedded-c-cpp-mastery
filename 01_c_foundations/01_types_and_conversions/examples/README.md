# Examples: types, integer sizes, promotion and conversions

Each file is one small program. Read the code first, guess what it will print, then build
and run it from this folder.

| File | What it shows |
|---|---|
| [integer_sizes.c](integer_sizes.c) | How big is an int? It depends on the platform |
| [promotion_and_conversions.c](promotion_and_conversions.c) | What C really does with mixed integer types |

## Build and run

```sh
gcc -std=c17 -Wall -Wextra -g integer_sizes.c -o integer_sizes && ./integer_sizes
gcc -std=c17 -Wall -Wextra -g promotion_and_conversions.c -o promotion_and_conversions && ./promotion_and_conversions
```

## Deliberate bugs

The `demo_ub_*` files contain a bug on purpose. Build them with the sanitizer flags shown
and read the report the program stops with.

| File | The bug |
|---|---|
| [demo_ub_u16_multiply.c](demo_ub_u16_multiply.c) | uint16_t * uint16_t overflows int |

```sh
gcc -std=c17 -Wall -Wextra -g -O0 -fsanitize=address,undefined demo_ub_u16_multiply.c -o demo_ub_u16_multiply && ./demo_ub_u16_multiply
```

`promotion_and_conversions.c` gives a warning (`-Wsign-compare`) on purpose: the compiler is
pointing at exactly what the example demonstrates. The comment at the top of the file
explains it.

Each file ends with an "Expected output" comment: what it prints on a 64-bit Linux PC. On a
32-bit microcontroller (Cortex-M), pointers and `long` are 4 bytes, so sizes can differ.
