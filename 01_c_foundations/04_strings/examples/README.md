# Examples: strings

Each file is one small program. Read the code first, guess what it will print, then build
and run it from this folder.

| File | What it shows |
|---|---|
| [ctype_pitfalls.c](ctype_pitfalls.c) | Always cast to unsigned char before calling isdigit() and friends |
| [literals_and_arrays.c](literals_and_arrays.c) | A C string is a char array that ends at the first '\0' |
| [snprintf_patterns.c](snprintf_patterns.c) | Format into a fixed buffer safely, and detect truncation |

## Build and run

```sh
gcc -std=c17 -Wall -Wextra -g ctype_pitfalls.c -o ctype_pitfalls && ./ctype_pitfalls
gcc -std=c17 -Wall -Wextra -g literals_and_arrays.c -o literals_and_arrays && ./literals_and_arrays
gcc -std=c17 -Wall -Wextra -g snprintf_patterns.c -o snprintf_patterns && ./snprintf_patterns
```

## Deliberate bugs

The `demo_ub_*` files contain a bug on purpose. Build them with the sanitizer flags shown
and read the report the program stops with.

| File | The bug |
|---|---|
| [demo_ub_missing_terminator.c](demo_ub_missing_terminator.c) | strlen on a non-string |
| [demo_ub_modify_literal.c](demo_ub_modify_literal.c) | Writing to a string literal |

```sh
gcc -std=c17 -Wall -Wextra -g -O0 -fsanitize=address,undefined demo_ub_missing_terminator.c -o demo_ub_missing_terminator && ./demo_ub_missing_terminator
gcc -std=c17 -Wall -Wextra -g -O0 -fsanitize=address,undefined demo_ub_modify_literal.c -o demo_ub_modify_literal && ./demo_ub_modify_literal
```

`snprintf_patterns.c` gives a warning (`-Wformat-truncation`) on purpose: the compiler is
pointing at exactly what the example demonstrates. The comment at the top of the file
explains it.

Each file ends with an "Expected output" comment: what it prints on a 64-bit Linux PC. On a
32-bit microcontroller (Cortex-M), pointers and `long` are 4 bytes, so sizes can differ.
