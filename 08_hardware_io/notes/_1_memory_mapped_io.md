# Memory-Mapped I/O

## The idea

On a microcontroller, peripherals (GPIO, UART, timers, ADC) appear as memory. The reference
manual gives each a **base address** and a list of **registers** at offsets from it:

```
GPIOA base = 0x4002'0000
  0x00 MODER    pin modes (2 bits per pin)
  0x14 ODR      output data
  0x18 BSRR     bit set/reset (write-only)
```

Writing a bit in `ODR` sets a pin's voltage. Reading `IDR` reads it.

## Accessing registers in C++

```cpp
struct GpioRegs {
    volatile uint32_t MODER;
    volatile uint32_t OTYPER;
    // ...
};
static_assert(offsetof(GpioRegs, ODR) == 0x14);           // verify against the datasheet
inline GpioRegs* const GPIOA = reinterpret_cast<GpioRegs*>(0x4002'0000);
```

- **`volatile` is mandatory.** Without it the compiler may merge, reorder or delete accesses
  ("why does my LED never turn on in -O2?").
- **Layout must match exactly.** Use `static_assert` with `offsetof` and `sizeof`.
- **Access width matters.** Some registers must be written as 32-bit words; a byte write may
  be ignored or fault.
- In C++20, compound assignment on `volatile` (`reg |= x`) is deprecated. Write
  `reg = reg | x` to make the read-modify-write explicit — this repo does.

## Read-modify-write races

`ODR = ODR | (1 << 5)` is **load, OR, store**. If an interrupt changes pin 3 between the
load and the store, that change is lost. Solutions, best first:

1. Hardware atomic registers: `BSRR` (STM32), `OUTSET`/`OUTCLR` (nRF, SAM), bit-banding (Cortex-M3/M4).
2. Disable interrupts around the RMW (see `02_oop/_4` RAII lock).
3. Own each register from a single context only.

## Type-safe fields

Raw masks like `(cr1 & ~(3U << 9)) | (2U << 9)` are easy to get wrong. Describing each field
once as `Field<Reg, Offset, Width>` lets the compiler build the masks and reject values that
don't fit. That's the same machine code with fewer bugs. Libraries: Kvasir, modm, regbits,
or vendor-generated C++ headers.

## HAL + mock = testable firmware

```
Application  ──uses──▶  ISerial (interface)
                            ▲             ▲
                 Stm32Uart (real HW)   MockSerial (host tests)
```

The application never touches registers directly, so you can run its logic, like the
command shell in `_3`, in CI on every commit. Only the thin real driver needs a board.
