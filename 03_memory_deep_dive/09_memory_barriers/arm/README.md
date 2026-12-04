# Bare-metal Cortex-M4 code

[barrier_sequences.c](barrier_sequences.c) shows where real Cortex-M4 firmware needs
`DMB`, `DSB` and `ISB`: enabling the FPU and the MPU, clearing an interrupt flag
before the handler returns, and sleeping with `WFI`. The instructions are written as
inline assembly (CMSIS spells them `__DMB()`, `__DSB()`, `__ISB()`), so you can see
each one. It runs on a microcontroller, not on your PC, so you build it with the Arm
cross-compiler and read the result instead of running it.

You need `arm-none-eabi-gcc` (`sudo apt install gcc-arm-none-eabi` on Debian or Ubuntu).
From this folder:

```sh
L=../../01_storage_layout/arm
arm-none-eabi-gcc -std=c17 -Wall -Wextra -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard -Os -g -nostartfiles -T $L/cortex_m4.ld barrier_sequences.c $L/startup_cm4.c -o barrier_sequences.elf
arm-none-eabi-objdump -d barrier_sequences.elf | less
```

- The start-up file and linker script come from
  [01_storage_layout/arm](../../01_storage_layout/arm/README.md), which explains them.
- In the `objdump` output, find `fpu_enable` and `mpu_enable` and check that each
  register write is followed by `dsb` and `isb`.
