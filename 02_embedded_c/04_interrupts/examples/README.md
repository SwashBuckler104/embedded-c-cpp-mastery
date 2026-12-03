# Examples: interrupts

Each file is one small program. Read the code first, guess what it will print, then build
and run it from this folder.

| File | What it shows |
|---|---|
| [signal_as_interrupt.c](signal_as_interrupt.c) | A POSIX signal as a stand-in for an interrupt on a PC |
| [vector_table.c](vector_table.c) | The Cortex-M vector table: an array of handler addresses |

## Build and run

```sh
gcc -std=c17 -Wall -Wextra -g signal_as_interrupt.c -o signal_as_interrupt && ./signal_as_interrupt
gcc -std=c17 -Wall -Wextra -g vector_table.c -o vector_table && ./vector_table
```

Each file ends with an "Expected output" comment: what it prints on a 64-bit Linux PC. On a
32-bit microcontroller (Cortex-M), pointers and `long` are 4 bytes, so sizes can differ.

The same ideas as real Cortex-M4 code, built with the Arm cross-compiler: [../arm/](../arm/).
