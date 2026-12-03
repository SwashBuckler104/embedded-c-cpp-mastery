# Examples: operators, precedence traps and sequencing

Each file is one small program. Read the code first, guess what it will print, then build
and run it from this folder.

| File | What it shows |
|---|---|
| [evaluation_order.c](evaluation_order.c) | What C promises about the order parts of an expression run in |
| [precedence_traps.c](precedence_traps.c) | Operator precedence mistakes that show up in driver code |

## Build and run

```sh
gcc -std=c17 -Wall -Wextra -g evaluation_order.c -o evaluation_order && ./evaluation_order
gcc -std=c17 -Wall -Wextra -g precedence_traps.c -o precedence_traps && ./precedence_traps
```

`precedence_traps.c` gives a warning (`-Wparentheses`) on purpose: the compiler is pointing
at exactly what the example demonstrates. The comment at the top of the file explains it.

Files that end with an "Expected output" comment show what they print on a 64-bit Linux PC.
`evaluation_order.c` has none, because the output changes between compilers or between runs.
On a 32-bit microcontroller (Cortex-M), pointers and `long` are 4 bytes, so sizes can
differ.
