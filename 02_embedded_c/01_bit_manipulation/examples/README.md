# Examples: bit manipulation

Each file is one small program. Read the code first, guess what it will print, then build
and run it from this folder.

| File | What it shows |
|---|---|
| [bit_ops_basics.c](bit_ops_basics.c) | set, clear, toggle and test bits, and read or write a multi-bit field |
| [bit_tricks.c](bit_tricks.c) | The classic bit identities, each one shown on a real value |

## Build and run

```sh
gcc -std=c17 -Wall -Wextra -g bit_ops_basics.c -o bit_ops_basics && ./bit_ops_basics
gcc -std=c17 -Wall -Wextra -g bit_tricks.c -o bit_tricks && ./bit_tricks
```

Each file ends with an "Expected output" comment: what it prints on a 64-bit Linux PC. On a
32-bit microcontroller (Cortex-M), pointers and `long` are 4 bytes, so sizes can differ.
