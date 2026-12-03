# Examples: pointers and arrays

Each file is one small program. Read the code first, guess what it will print, then build
and run it from this folder.

| File | What it shows |
|---|---|
| [decay_and_sizeof.c](decay_and_sizeof.c) | An array turns into a pointer and loses its length; where `sizeof` is wrong |
| [pointer_arithmetic.c](pointer_arithmetic.c) | `p + 1` moves one element; pointer differences; looping to one past the end |
| [multidim_arrays.c](multidim_arrays.c) | How a 2D array sits in memory, and why it isn't a `**` |

## Build and run

```sh
gcc -std=c17 -Wall -Wextra -g decay_and_sizeof.c -o decay_and_sizeof && ./decay_and_sizeof
gcc -std=c17 -Wall -Wextra -g pointer_arithmetic.c -o pointer_arithmetic && ./pointer_arithmetic
gcc -std=c17 -Wall -Wextra -g multidim_arrays.c -o multidim_arrays && ./multidim_arrays
```

`decay_and_sizeof.c` gives a `-Wsizeof-array-argument` warning on purpose: the compiler is
pointing out the exact bug the example demonstrates.

The outputs assume a 64-bit PC, where a pointer is 8 bytes. On a 32-bit microcontroller
(Cortex-M) a pointer is 4 bytes.
