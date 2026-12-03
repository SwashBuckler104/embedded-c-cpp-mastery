# 02 · Embedded C

C as it's used on microcontrollers: bits in registers, bytes on wires, interrupts, peripherals,
and the patterns that keep firmware testable on a host. Hardware is simulated so every example
runs on a laptop, and the code is plain C17.

**Prerequisites:** [01 C foundations](../01_c_foundations/README.md), especially pointers,
`const`/`volatile` and undefined behaviour.

## Topics

`[CORE]` marks core interview topics.

- [ ] [01 Bit manipulation](01_bit_manipulation/README.md) `[CORE]`: set/clear/toggle, fields, `x & (x-1)`, align up/down, popcount, reversal
- [ ] [02 Endianness and portable serialisation](02_endianness_and_serialisation/README.md) `[CORE]`: byte order, swaps, load/store helpers, wire formats
- [ ] [03 Memory-mapped I/O](03_memory_mapped_io/README.md): register maps, access types (W1C, read-to-clear, write-only), set/reset registers, bit-banding, host-testing drivers
- [ ] [04 Interrupts](04_interrupts/README.md): vector table, NVIC priorities and preemption, ISR rules, nesting-safe PRIMASK/BASEPRI critical sections, latency
- [ ] [05 Peripherals by example](05_peripherals/README.md): timer/PWM and baud arithmetic, interrupt-driven UART, ADC with VREFINT, circular DMA receive, I2C transactions
- [ ] [06 Fixed-point arithmetic](06_fixed_point/README.md): Q formats, wide intermediates, rounding, saturation, anti-windup PI, table-based sine, integer sqrt
- [ ] [07 Debouncing, watchdogs, state machines, the super-loop](07_debounce_watchdog_superloop/README.md): counter and shift-register debouncing, gesture and parser state machines, wrap-safe scheduling, watchdog supervision
- [ ] [08 Boot and clocks](08_boot_and_clocks/README.md): reset sequence, constructors, PLL and flash wait states, reset causes, bootloader validation and jump, A/B slots with rollback
- [ ] [09 Protocols and integrity](09_protocols_and_integrity/README.md): checksums, CRC parameters and tables, SLIP and COBS framing, Modbus byte order, CAN signals, arbitration and filters
- [ ] [10 HAL design in C](10_hal_design/README.md): opaque handles and static pools, ops tables, dependency injection, per-instance state, strict fakes with fault injection

## Working through a topic

Open the topic's `README.md`: it gives the study order (lesson, then examples, then
exercises) and the commands. Every example and exercise is one C file you build and run
with a single command, for example:

```sh
cd 01_bit_manipulation/exercises/01_warmup_set_clear_toggle
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
```

Exercises print a `PASS` or `FAIL` line for each check. You're done when every line says
`PASS`. Topic 04 also has real Cortex-M4 code in `arm/`, built with the Arm cross-compiler.

