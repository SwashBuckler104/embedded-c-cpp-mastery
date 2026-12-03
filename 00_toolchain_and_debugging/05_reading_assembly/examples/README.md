# Examples: reading generated assembly

| File | What it shows |
|---|---|
| [asm_tour.c](asm_tour.c) | Small functions with their real x86-64 and Cortex-M4 assembly in the comments: struct offsets, loops turned into moving pointers, `volatile` polling, argument registers |

## Build and run

```sh
gcc -std=c17 -Wall -Wextra -g asm_tour.c -o asm_tour && ./asm_tour
```

The output only shows that the functions work. The interesting part is the assembly. Print
it yourself and compare it with the listings in the comments:

```sh
gcc -O2 -S -fno-asynchronous-unwind-tables asm_tour.c -o -
objdump -d --no-show-raw-insn asm_tour
arm-none-eabi-gcc -O2 -mcpu=cortex-m4 -mthumb -S asm_tour.c -o -
```

The last command needs the Arm cross-compiler (`sudo apt install gcc-arm-none-eabi`). You
can also paste the file into Compiler Explorer (godbolt.org) and pick both compilers.
