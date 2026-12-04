# Examples: hardware memory barriers

Each file is one small program. Read the code first, guess what it will print, then build
and run it from this folder.

| File | What it shows |
|---|---|
| [fences_message_passing.c](fences_message_passing.c) | Publishing data to another thread with release and acquire |

## Build and run

```sh
gcc -std=c17 -Wall -Wextra -g -pthread fences_message_passing.c -o fences_message_passing && ./fences_message_passing
```

Each file ends with an "Expected output" comment: what it prints on a 64-bit Linux PC. On a
32-bit microcontroller (Cortex-M), pointers and `long` are 4 bytes, so sizes can differ.

The same ideas as real Cortex-M4 code, built with the Arm cross-compiler: [../arm/](../arm/).
