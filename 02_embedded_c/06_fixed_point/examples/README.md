# Examples: fixed-point arithmetic

Each file is one small program. Read the code first, guess what it will print, then build
and run it from this folder.

| File | What it shows |
|---|---|
| [q_formats.c](q_formats.c) | Fixed point: a real number stored as an integer count of a fixed fraction |
| [rounding_and_saturation.c](rounding_and_saturation.c) | The three decisions in every fixed-point operation |

## Build and run

```sh
gcc -std=c17 -Wall -Wextra -g q_formats.c -o q_formats && ./q_formats
gcc -std=c17 -Wall -Wextra -g rounding_and_saturation.c -o rounding_and_saturation && ./rounding_and_saturation
```

Each file ends with an "Expected output" comment: what it prints on a 64-bit Linux PC. On a
32-bit microcontroller (Cortex-M), pointers and `long` are 4 bytes, so sizes can differ.
