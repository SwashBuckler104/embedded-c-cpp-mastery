# Examples: `const`, `volatile` and reading declarations

Each file is one small program. Read the code first, guess what it will print, then build
and run it from this folder.

| File | What it shows |
|---|---|
| [const_pointer_variants.c](const_pointer_variants.c) | Where const sits decides WHAT is read-only |
| [volatile_register.c](volatile_register.c) | volatile makes every read and write of a register really happen |

## Build and run

```sh
gcc -std=c17 -Wall -Wextra -g const_pointer_variants.c -o const_pointer_variants && ./const_pointer_variants
gcc -std=c17 -Wall -Wextra -g volatile_register.c -o volatile_register && ./volatile_register
```

Each file ends with an "Expected output" comment: what it prints on a 64-bit Linux PC. On a
32-bit microcontroller (Cortex-M), pointers and `long` are 4 bytes, so sizes can differ.
