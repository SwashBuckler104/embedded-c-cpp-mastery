# Examples: strict aliasing and type punning

Each file is one small program. Read the code first, guess what it will print, then build
and run it from this folder.

| File | What it shows |
|---|---|
| [aliasing_rules.c](aliasing_rules.c) | Which pointer types may access an object (the "effective type" rule) |
| [bit_cast.cpp](bit_cast.cpp) | std::bit_cast: a well-defined, constexpr view of an object's bits (C++20) |
| [union_punning.c](union_punning.c) | Reading a different union member reinterprets the bytes (in C) |

## Build and run

```sh
gcc -std=c17 -Wall -Wextra -g aliasing_rules.c -o aliasing_rules && ./aliasing_rules
g++ -std=c++20 -Wall -Wextra -g bit_cast.cpp -o bit_cast && ./bit_cast
gcc -std=c17 -Wall -Wextra -g union_punning.c -o union_punning && ./union_punning
```

## Deliberate bugs

The `demo_ub_*` files contain a bug on purpose. Build them with the sanitizer flags shown
and read the report the program stops with. No sanitizer catches
`demo_ub_no_strict_aliasing_flag.c`: its comment says what does.

| File | The bug |
|---|---|
| [demo_ub_no_strict_aliasing_flag.c](demo_ub_no_strict_aliasing_flag.c) | An aliasing violation that `-fno-strict-aliasing` makes predictable |

```sh
gcc -std=c17 -Wall -Wextra -g -O2 -fno-strict-aliasing demo_ub_no_strict_aliasing_flag.c -o demo && ./demo
```

Each file ends with an "Expected output" comment: what it prints on a 64-bit Linux PC. On a
32-bit microcontroller (Cortex-M), pointers and `long` are 4 bytes, so sizes can differ.
