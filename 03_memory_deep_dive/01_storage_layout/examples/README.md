# Examples: storage layout

Each file is one small program. Read the code first, guess what it will print, then build
and run it from this folder.

| File | What it shows |
|---|---|
| [host_sections.c](host_sections.c) | Where each kind of object lives in a running program |
| [stack_growth.c](stack_growth.c) | Every call pushes a frame, and the stack grows down |

## Build and run

```sh
gcc -std=c17 -Wall -Wextra -g host_sections.c -o host_sections && ./host_sections
gcc -std=c17 -Wall -Wextra -g stack_growth.c -o stack_growth && ./stack_growth
```

The same ideas as real Cortex-M4 code, built with the Arm cross-compiler: [../arm/](../arm/).

Neither file has an "Expected output" comment: they print addresses, which change between
runs (address space layout randomisation), and stack sizes, which change between compilers.
