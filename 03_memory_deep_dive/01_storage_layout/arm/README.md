# Bare-metal Cortex-M4 code

This folder is a complete, minimal Cortex-M4 program with no vendor code:

| File | What it is |
|---|---|
| [main.c](main.c) | a few objects of each storage class (`.rodata`, `.data`, `.bss`, `.noinit`) |
| [startup_cm4.c](startup_cm4.c) | the vector table and the reset handler: copies `.data` from flash, zeroes `.bss`, calls `main()` |
| [cortex_m4.ld](cortex_m4.ld) | the linker script: where flash and RAM are, and which section goes where |

It runs on a microcontroller, not on your PC, so you build it with the Arm cross-compiler
and read the result instead of running it. Other topics' `arm/` folders reuse
`startup_cm4.c` and `cortex_m4.ld` from here.

You need `arm-none-eabi-gcc` (`sudo apt install gcc-arm-none-eabi` on Debian or Ubuntu).
From this folder:

```sh
arm-none-eabi-gcc -std=c17 -Wall -Wextra -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard -Os -g -nostartfiles -T cortex_m4.ld -Wl,-Map=storage_layout.map main.c startup_cm4.c -o storage_layout.elf
arm-none-eabi-size storage_layout.elf
arm-none-eabi-nm -n storage_layout.elf
less storage_layout.map
```

- `-mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard` select the CPU, the Thumb
  instruction set and the single-precision FPU.
- `-nostartfiles -T cortex_m4.ld` replace the PC start-up code with the MCU's own.
- `-Wl,-Map=storage_layout.map` asks the linker for a map file: every section and
  symbol with its address and size.
- `arm-none-eabi-size` prints `text`, `data` and `bss`. Flash used is
  `text + data` (the initial values of `.data` live in flash); RAM used is
  `data + bss`, plus the stack and heap the linker script reserves.
