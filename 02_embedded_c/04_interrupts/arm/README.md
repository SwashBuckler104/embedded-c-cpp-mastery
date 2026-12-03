# Bare-metal Cortex-M4 code

[irq_demo.c](irq_demo.c) configures SysTick and the NVIC and uses critical sections on a
real Cortex-M4, with the register addresses and instructions written out (no vendor
headers, so every access is visible). It runs on a microcontroller, not on your PC, so you
build it with the Arm cross-compiler and read the result instead of running it.

You need `arm-none-eabi-gcc` (`sudo apt install gcc-arm-none-eabi` on Debian or Ubuntu).
From this folder:

```sh
L=../../../03_memory_deep_dive/01_storage_layout/arm
arm-none-eabi-gcc -std=c17 -Wall -Wextra -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard -Os -g -nostartfiles -T $L/cortex_m4.ld irq_demo.c $L/startup_cm4.c -o irq_demo.elf
arm-none-eabi-size irq_demo.elf
arm-none-eabi-objdump -d irq_demo.elf | less
```

- `-mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard` select the CPU, the Thumb
  instruction set and the single-precision FPU.
- `-nostartfiles -T cortex_m4.ld` replace the PC start-up code with the MCU's own: the
  linker script places the vector table, code and data in flash and RAM, and
  `startup_cm4.c` holds the vector table and the reset handler.
- `arm-none-eabi-objdump -d` shows the instructions, so you can find `SysTick_Handler`, the
  `cpsid i` of the critical section, and the vector table entries.
