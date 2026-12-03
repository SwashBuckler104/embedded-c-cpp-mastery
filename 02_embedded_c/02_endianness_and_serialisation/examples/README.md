# Examples: endianness and portable serialisation

Each file is one small program. Read the code first, guess what it will print, then build
and run it from this folder.

| File | What it shows |
|---|---|
| [detect_and_swap.c](detect_and_swap.c) | How a multi-byte value is laid out in memory, and how to swap it |
| [portable_serialise.c](portable_serialise.c) | Put values on the wire byte by byte, never by copying structs |

## Build and run

```sh
gcc -std=c17 -Wall -Wextra -g detect_and_swap.c -o detect_and_swap && ./detect_and_swap
gcc -std=c17 -Wall -Wextra -g portable_serialise.c -o portable_serialise && ./portable_serialise
```

Each file ends with an "Expected output" comment: what it prints on a 64-bit Linux PC. On a
32-bit microcontroller (Cortex-M), pointers and `long` are 4 bytes, so sizes can differ.
