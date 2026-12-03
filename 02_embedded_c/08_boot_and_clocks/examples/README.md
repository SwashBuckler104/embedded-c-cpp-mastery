# Examples: boot

Each file is one small program. Read the code first, guess what it will print, then build
and run it from this folder.

| File | What it shows |
|---|---|
| [clock_tree.c](clock_tree.c) | An MCU clock tree in numbers (STM32F4 with an 8 MHz crystal) |
| [init_order.c](init_order.c) | What runs before main, and in which order |

## Build and run

```sh
gcc -std=c17 -Wall -Wextra -g clock_tree.c -o clock_tree && ./clock_tree
gcc -std=c17 -Wall -Wextra -g init_order.c -o init_order && ./init_order
```

Each file ends with an "Expected output" comment: what it prints on a 64-bit Linux PC. On a
32-bit microcontroller (Cortex-M), pointers and `long` are 4 bytes, so sizes can differ.
