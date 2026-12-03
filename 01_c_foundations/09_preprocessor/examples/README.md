# Examples: the preprocessor

Each file is one small program. Read the code first, guess what it will print, then build
and run it from this folder.

| File | What it shows |
|---|---|
| [conditional_compilation.c](conditional_compilation.c) | #if chooses which code gets compiled |
| [macro_pitfalls.c](macro_pitfalls.c) | Why every macro needs parentheses, and why inline functions are safer |
| [x_macros.c](x_macros.c) | One list, and the enum and every table generated from it |

## Build and run

```sh
gcc -std=c17 -Wall -Wextra -g conditional_compilation.c -o conditional_compilation && ./conditional_compilation
gcc -std=c17 -Wall -Wextra -g macro_pitfalls.c -o macro_pitfalls && ./macro_pitfalls
gcc -std=c17 -Wall -Wextra -g x_macros.c -o x_macros && ./x_macros
```

Files that end with an "Expected output" comment show what they print on a 64-bit Linux PC.
`conditional_compilation.c` has none, because the output changes between compilers or
between runs. On a 32-bit microcontroller (Cortex-M), pointers and `long` are 4 bytes, so
sizes can differ.
