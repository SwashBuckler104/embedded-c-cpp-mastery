# 02 · Embedded C

C as it's used on microcontrollers: bits in registers, bytes on wires, interrupts, peripherals,
and the patterns that keep firmware testable on a host. Hardware is simulated so every example
runs on a laptop, and the code is plain C17.

**Prerequisites:** [01 C foundations](../01_c_foundations/README.md), especially pointers,
`const`/`volatile` and undefined behaviour.

## Topics

`[CORE]` marks core interview topics.

- [ ] [01 Bit manipulation](01_bit_manipulation/lesson.md) `[CORE]`: set/clear/toggle, fields, `x & (x-1)`, align up/down, popcount, reversal
- [ ] [02 Endianness and portable serialisation](02_endianness_and_serialisation/lesson.md) `[CORE]`: byte order, swaps, load/store helpers, wire formats
- [ ] [03 Memory-mapped I/O](03_memory_mapped_io/lesson.md): register maps, access types (W1C, read-to-clear, write-only), set/reset registers, bit-banding, host-testing drivers
- [ ] [04 Interrupts](04_interrupts/lesson.md): vector table, NVIC priorities and preemption, ISR rules, nesting-safe PRIMASK/BASEPRI critical sections, latency
- [ ] [05 Peripherals by example](05_peripherals/lesson.md): timer/PWM and baud arithmetic, interrupt-driven UART, ADC with VREFINT, circular DMA receive, I2C transactions
- [ ] [06 Fixed-point arithmetic](06_fixed_point/lesson.md): Q formats, wide intermediates, rounding, saturation, anti-windup PI, table-based sine, integer sqrt
- [ ] [07 Debouncing, watchdogs, state machines, the super-loop](07_debounce_watchdog_superloop/lesson.md): counter and shift-register debouncing, gesture and parser state machines, wrap-safe scheduling, watchdog supervision
- [ ] [08 Boot and clocks](08_boot_and_clocks/lesson.md): reset sequence, constructors, PLL and flash wait states, reset causes, bootloader validation and jump, A/B slots with rollback
- [ ] [09 Protocols and integrity](09_protocols_and_integrity/lesson.md): checksums, CRC parameters and tables, SLIP and COBS framing, Modbus byte order, CAN signals, arbitration and filters
- [ ] [10 HAL design in C](10_hal_design/lesson.md): opaque handles and static pools, ops tables, dependency injection, per-instance state, strict fakes with fault injection

```sh
ctest --preset asan-ubsan -L exercise -R bit_manipulation --output-on-failure
```
