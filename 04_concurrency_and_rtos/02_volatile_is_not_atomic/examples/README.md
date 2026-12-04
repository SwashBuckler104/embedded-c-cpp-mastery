# Examples: `volatile` is not atomic, and not a barrier

Each file is one small program. Read the code first, guess what it will print, then build
and run it from this folder.

| File | What it shows |
|---|---|
| [atomic_fix.c](atomic_fix.c) | The shared counter done right, with C11 <stdatomic.h> |
| [volatile_correct_uses.c](volatile_correct_uses.c) | The two jobs volatile is really for |

## Build and run

```sh
gcc -std=c17 -Wall -Wextra -g atomic_fix.c -o atomic_fix && ./atomic_fix
gcc -std=c17 -Wall -Wextra -g volatile_correct_uses.c -o volatile_correct_uses && ./volatile_correct_uses
```

## Deliberate bugs

The `demo_ub_*` files contain a bug on purpose. Build them with the sanitizer flags shown
and read the report the program stops with. It is C++ because ThreadSanitizer does not
work with C11 `<threads.h>` on GCC 11 and Clang 14.

| File | The bug |
|---|---|
| [demo_ub_volatile_lost_updates.cpp](demo_ub_volatile_lost_updates.cpp) | volatile counter, two threads |

```sh
g++ -std=c++20 -Wall -Wextra -g -O0 -fsanitize=thread demo_ub_volatile_lost_updates.cpp -o demo_ub_volatile_lost_updates && setarch -R ./demo_ub_volatile_lost_updates
```

Each file ends with an "Expected output" comment: what it prints on a 64-bit Linux PC. On a
32-bit microcontroller (Cortex-M), pointers and `long` are 4 bytes, so sizes can differ.
