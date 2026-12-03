# Examples: debouncing, watchdogs, state machines and the super-loop

Each file is one small program. Read the code first, guess what it will print, then build
and run it from this folder.

| File | What it shows |
|---|---|
| [debounce_methods.c](debounce_methods.c) | Two standard debounce filters, run on one bouncy button press |
| [superloop.c](superloop.c) | One loop that runs each job when it is due: the simplest architecture |

## Build and run

```sh
gcc -std=c17 -Wall -Wextra -g debounce_methods.c -o debounce_methods && ./debounce_methods
gcc -std=c17 -Wall -Wextra -g superloop.c -o superloop && ./superloop
```

Each file ends with an "Expected output" comment: what it prints on a 64-bit Linux PC. On a
32-bit microcontroller (Cortex-M), pointers and `long` are 4 bytes, so sizes can differ.
