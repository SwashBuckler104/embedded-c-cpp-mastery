# Memory-mapped I/O: register maps, access types, set/clear registers, bit-banding

## 1. Why it matters

On a microcontroller, every peripheral (GPIO, timers, UARTs, ADCs, DMA) is controlled by reading
and writing addresses. A driver is mostly a sequence of register accesses in the right order, with
the right width, respecting each bit's access type. Getting one wrong produces the classic
symptoms: a mode that can't be lowered, interrupt flags that vanish, a pin glitch when an ISR
touches the same port, or a byte lost because someone read the data register twice.

## 2. Mental model

The CPU's address space contains RAM, flash and peripheral register blocks. A register looks like
memory, but it isn't: a load or store goes over the bus to hardware that may react.

```
 0xE000_0000  System (NVIC, SysTick, SCB)
 0x4000_0000  Peripherals ──┬─ 0x4002_0000 GPIOA: MODER OTYPER ... IDR ODR BSRR
                            ├─ 0x4001_1000 USART1: SR DR BRR CR1 ...
                            └─ 0x4000_0000 TIM2:  CR1 CR2 ... SR ... CNT PSC ARR CCR1-4
 0x2000_0000  SRAM
 0x0800_0000  Flash

 a register is not RAM:
   read  DR    -> pops the receive FIFO        (rc_r: read clears)
   write ICR=1 -> clears an interrupt flag      (rc_w1: write 1 to clear)
   write BSRR  -> changes ODR bits              (w: write-only, set/reset)
   read  SR    -> may change between two reads  (hardware updates it)
```

Access-type labels from datasheets:

| Label | Meaning | Correct C |
|---|---|---|
| `rw` | read/write | `r->CR = (r->CR & ~MASK) \| value;` |
| `r` | read-only | `volatile const` member |
| `w` | write-only (reads return 0 or junk) | write whole values; keep a RAM shadow for read-modify-write |
| `rc_w1` | write 1 to clear | `r->ICR = FLAG;` (never `\|=`) |
| `rc_w0` | write 0 to clear | `r->SR = ~FLAG;` |
| `rc_r` | cleared by reading | read once into a local |
| `t` / `rs` | toggle / set-only | write the bits to change |

## 3. Core concepts

### 3.1 Register maps as structs
[examples/register_map.c](examples/register_map.c) describes a timer the way CMSIS device headers
do: a struct whose members sit at the datasheet's offsets, with **explicit reserved arrays** for
gaps, `volatile` on every register, and `_Static_assert` on the offsets.

```c
typedef struct {
    volatile uint32_t CR1;     /* 0x00 */
    volatile uint32_t CR2;     /* 0x04 */
    uint32_t RESERVED0[2];     /* 0x08-0x0F */
    volatile uint32_t SR;      /* 0x10 */
    ...
    volatile uint32_t CCR[4];  /* 0x34-0x40 */
} tim_regs_t;
_Static_assert(offsetof(tim_regs_t, CCR) == 0x34, "CCR offset");
#define TIM2 ((tim_regs_t *)0x40000000u)
```

Field macros follow the `_Pos`/`_Msk` convention, so a field update is always
`(reg & ~X_Msk) | ((v << X_Pos) & X_Msk)`. Exercise 02 turns a datasheet table into a struct, and
exercise 04 is the classic bug of OR-ing a new field value over the old one.

### 3.2 Width matters
A 16-bit register must be accessed with a 16-bit load or store on many peripherals, and some
registers fault on byte access. Declare the member with the right type (`volatile uint16_t`), and
pad the slot explicitly. Compilers may split or merge accesses to bit-fields, which is one more
reason not to overlay bit-field structs on registers (see
[01 C foundations: structs and bit-fields](../../01_c_foundations/06_structs_unions_enums/lesson.md)).

### 3.3 Side effects: read once, clear exactly what you handled
Read a status register **once** into a local and decide everything from that snapshot (exercise
6). The second read may differ, or the first may already have cleared something. Acknowledge
exactly the flags you serviced. `ICR = ISR` or `SR |= FLAG` on a W1C register clears flags that
arrived since you looked. The STM32 receive-error flags show a multi-step clear: read `SR`, then
read `DR`.

### 3.4 Set/reset registers: atomic pin changes
`GPIOx->ODR |= PIN5` is a read-modify-write. If an interrupt changes another pin of the same port
between the read and the write, the main loop writes back the stale value and undoes it. That race
is reproduced in [04 Concurrency: volatile is not atomic](../../04_concurrency_and_rtos/02_volatile_is_not_atomic/lesson.md).
A **bit set/reset register** (`BSRR`: low half sets, high half resets) changes any combination of
pins in one write, with no read at all (exercise 03). Many peripherals offer the same idea as
`SET`/`CLR`/`TGL` alias registers (NXP, Microchip, TI).

### 3.5 Bit-banding (Cortex-M3/M4)
Each bit of the first 1 MB of SRAM and of the peripheral region has its own word in an alias
region: `alias = base + byte_offset * 32 + bit * 4`. Writing that word sets or clears the single bit
atomically ([examples/bitband.c](examples/bitband.c), exercise 05). It isn't available on M0/M0+, M7
or ARMv8-M (M23/M33). Portable code uses set/clear registers, `LDREX`/`STREX`, or a short critical
section instead.

### 3.6 Ordering: barriers after critical writes
Writes to peripherals may be buffered. Clearing an interrupt flag as the last statement of an ISR
can let the ISR return before the write lands, so the interrupt fires again immediately. Before
sleeping (`WFI`) after configuring a wake-up source, or after changing the MPU or vector table, the
Cortex-M architecture asks for `__DSB()` (and `__ISB()` for instruction-side changes). Details in
[03 Memory: hardware barriers](../../03_memory_deep_dive/README.md).

### 3.7 Testing drivers on a PC
Registers with side effects can't be simulated by plain RAM. Route every access through
`mmio_read`/`mmio_write`: on target they are `static inline` single loads and stores, and in a host
test they are hooks that count accesses and model the hardware
([examples/mmio_accessors.c](examples/mmio_accessors.c)). Exercises 03, 06 and 07 test real driver
logic this way, catching double reads, forbidden writes and missed flag handling, all before any
board exists. Pointing the driver at a register block passed as a parameter (instead of a fixed
`#define`) also allows several instances and makes this testing possible. That's the HAL design of
topic 10.

## 4. Pitfalls and UB

| Mistake | Consequence |
|---|---|
| missing `volatile` on a register | polls hoisted, writes merged or deleted |
| `REG \|= value << POS` to change a field | old bits never clear (exercise 04) |
| `SR \|= FLAG` / `ICR = ISR` on W1C flags | clears events you never handled |
| reading a status or data register twice | lost bytes, torn decisions (exercise 06) |
| read-modify-write of a write-only register | writes back junk: keep a shadow copy |
| `ODR \|= PIN` while an ISR drives other pins | stale write-back undoes the ISR's change; use `BSRR` |
| wrong access width (byte access to a word register) | bus fault, or a write that doesn't take |
| missing reserved padding in the struct | every later register at the wrong address |
| clearing the IRQ flag last in the ISR without a barrier | spurious re-entry of the ISR |
| bit-field structs over registers | layout and access width are the compiler's choice |

## 5. MISRA / CERT lens

- **MISRA C:2012** forbids casting an integer to a pointer to an object (Rule 11.4, advisory) and
  converting between pointers to objects and integers in general (Rules 11.4 to 11.6). Register
  access is the classic documented deviation, isolated in device headers. Rules on `volatile`
  usage and side effects (13.2) apply to register reads in expressions: never two volatile accesses
  in one expression whose order matters.
- Dir 4.9 prefers functions to function-like macros, which is why many modern HALs use
  `static inline` accessors and field helpers instead of macro soup.
- **CERT C:** don't access a variable through a pointer of an incompatible type (EXP39-C), and treat
  values read from hardware as untrusted input, validating them before use like any external data.

## 6. Interview questions

1. How do you define and access a peripheral register in C?
   <details><summary>Answer</summary>

   A struct of `volatile uint32_t` members laid out at the datasheet's offsets, with explicit
   reserved padding and `_Static_assert(offsetof(...))` checks, plus a `#define` casting the base
   address to a pointer to the struct (`#define UART1 ((uart_regs_t *)0x40011000u)`). Read-only
   registers are `volatile const`. Fields are changed with mask-and-shift read-modify-writes, or
   through set/clear registers.
   </details>
2. Why is `GPIOA->ODR |= (1 << 5);` potentially wrong, and what do you use instead?
   <details><summary>Answer</summary>

   It's a non-atomic read-modify-write. An ISR changing another pin of the port between the read
   and the write gets undone. Use the bit set/reset register (`BSRR = 1u << 5`), bit-banding on
   M3/M4, or a critical section around the read-modify-write.
   </details>
3. What's a write-1-to-clear register, and how do you clear one flag correctly?
   <details><summary>Answer</summary>

   Writing 1 to a bit clears it, and writing 0 has no effect. Write exactly the flag:
   `r->ICR = FLAG;`. `r->ICR |= FLAG` or `r->ISR |= FLAG` reads all pending flags and writes them
   back, clearing events nobody handled.
   </details>
4. How do you safely update a field in a write-only register?
   <details><summary>Answer</summary>

   Keep a RAM shadow of the last value written. Modify the shadow (`shadow = (shadow & ~MASK) | v`),
   then write the whole shadow to the register. Initialise the shadow when the peripheral is reset.
   Protect the shadow update with a critical section if ISRs also change it.
   </details>
5. What is bit-banding?
   <details><summary>Answer</summary>

   On Cortex-M3/M4, each bit of the first 1 MB of SRAM and of the peripheral region is mapped to its
   own 32-bit word in an alias region (`alias = base + byte_offset * 32 + bit * 4`). A write to the
   alias word atomically sets or clears that bit, and a read returns it as 0 or 1. It's not
   available on M0/M7/M33.
   </details>
6. How would you unit-test a UART driver without hardware?
   <details><summary>Answer</summary>

   Make the driver take a pointer to its register block, and route register accesses through a thin
   access layer. In the test, back the registers with a struct in RAM and implement the access layer
   to model the hardware (status flags, read-to-clear data, write-1-to-clear flags) and to record
   accesses. Then assert on the driver's behaviour and its exact register traffic.
   </details>
7. Why might an ISR fire twice for one event?
   <details><summary>Answer</summary>

   The flag was cleared too late (the write was still buffered when the ISR returned), the clear
   wrote the wrong bits, or the source is level-triggered and still active. Clear the source early
   in the ISR, and use `__DSB()` before returning if the clear is the last action.
   </details>

## 7. Exercises

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | quiz | [The right access for each register type](exercises/01_warmup_register_types_quiz/README.md) |
| 02 | warm-up | implement | [Write a register map from a datasheet table](exercises/02_warmup_register_map_struct/README.md) |
| 03 | core | implement | [A GPIO driver that never read-modify-writes the output register](exercises/03_core_gpio_bsrr_driver/README.md) |
| 04 | core | find the bug | [The mode that can only ever go up](exercises/04_core_find_bug_field_not_cleared/README.md) |
| 05 | core | implement | [Bit-band alias addresses](exercises/05_core_bitband_alias/README.md) |
| 06 | core | implement | [Read a status register exactly once](exercises/06_core_read_status_once/README.md) |
| 07 | interview | implement | [Write a polled SPI driver from its register description](exercises/07_interview_spi_register_driver/README.md) |

```sh
cmake --preset asan-ubsan && cmake --build --preset asan-ubsan
ctest --preset asan-ubsan -L exercise -R memory_mapped_io --output-on-failure
```

## 8. Further reading

- Joseph Yiu, *The Definitive Guide to ARM Cortex-M3 and Cortex-M4 Processors*, 3rd ed. (Newnes,
  2014): the chapters on the memory system (memory map, bit-band operations) and on memory barriers.
- Arm, *CMSIS-Core* documentation (free, arm-software.github.io/CMSIS_6): the device header
  conventions (`__IO`, `__I`, `_Pos`/`_Msk`) and the barrier intrinsics.
- STMicroelectronics, *RM0090 reference manual* (STM32F405/407, free): the GPIO chapter (BSRR) and
  the USART status register clearing sequences, as a concrete example of every access type above.
- Elecia White, *Making Embedded Systems*, 2nd ed. (O'Reilly, 2024): the material on reading
  datasheets, register access and peripheral drivers.
- James W. Grenning, *Test-Driven Development for Embedded C* (Pragmatic Bookshelf, 2011): testing
  drivers off-target with fake register access.
