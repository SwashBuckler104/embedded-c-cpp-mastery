# Boot: from reset to `main`, clocks, and bootloaders

## 1. Why it matters

Everything that runs before `main` decides whether the rest of the firmware has a chance: the
stack pointer, the clock tree, flash wait states, the FPU, and, on any product that updates in
the field, a bootloader that picks a good image and hands over the CPU cleanly. Mistakes here
don't give error messages. They give a board that hard-faults before the first line of `main`,
runs at the wrong speed, or bricks itself after an interrupted update.

## 2. Mental model

```
 power on / reset pin / watchdog / software reset
        │
        ▼
 hardware: SP  = word 0 of the vector table (at address 0, or VTOR)
           PC  = word 1 (the reset handler, Thumb bit set)
           clock = internal RC oscillator (for example 16 MHz HSI); PLL off; most peripherals off
        │
        ▼
 Reset_Handler (startup code)
   1. copy .data from flash, zero .bss                 (03_memory_deep_dive/01)
   2. SystemInit: enable the FPU (CPACR), set VTOR
   3. clocks: start the crystal (with a timeout), configure the PLL,
              raise flash wait states, switch SYSCLK, set bus prescalers
   4. run constructors (.init_array)
   5. main()  ──► never returns
        │
        └─ optional bootloader path: validate an application image ─► VTOR, MSP ─► jump

 STM32F4-style clock tree:
   HSE 8 MHz ─/M─► 2 MHz ─xN─► VCO 336 MHz ─/P─► SYSCLK 168 MHz ─┬─ AHB  ─► HCLK 168 MHz
                                         └─/Q─► 48 MHz USB        ├─ APB1 /4 ─► 42 MHz  (timers 84)
                                                                  └─ APB2 /2 ─► 84 MHz  (timers 168)
```

## 3. Core concepts

### 3.1 The vector table and the reset handler
A Cortex-M core needs no boot code to set up its stack: it reads word 0 into SP and word 1 into
PC. Every entry after that is a handler address with bit 0 set (Thumb state; a cleared bit
faults on the first instruction). The table sits at address 0 (usually aliased to the start of
flash) until software writes another address into VTOR. The reset handler's first job, initialising
`.data` and `.bss`, is the subject of
[03 Storage layout](../../03_memory_deep_dive/01_storage_layout/lesson.md), which has a complete
startup file and linker script for a Cortex-M4.

### 3.2 What runs before `main`
After memory, `SystemInit` enables the FPU before any floating-point instruction can run (the
compiler may emit them in code you don't expect), sets up clocks, and then the C runtime runs
constructors from `.init_array`, which GCC and Clang support in C with
`__attribute__((constructor(N)))`. Lower priority numbers run first, and constructors without a
priority run last ([examples/init_order.c](examples/init_order.c)). Destructors run only when
`main` returns or `exit` is called, which on bare metal usually means never (exercise 02).

### 3.3 Clocks
Out of reset the core runs from an internal RC oscillator: a few percent accurate, fine for
start-up, too loose for USB or high UART baud rates. The start-up code enables the crystal (HSE)
and waits for its ready flag with a **timeout**, since a crystal that never starts leaves the flag
clear forever. Then it configures the PLL. Each divider has a legal range: VCO input, VCO output,
the core maximum and an exact 48 MHz for USB ([examples/clock_tree.c](examples/clock_tree.c),
exercise 03). Bus prescalers keep APB clocks under their limits, and on STM32 parts a timer
behind a divided APB bus runs at twice the bus clock, a frequent source of wrong PWM
frequencies.

### 3.4 Flash wait states
Flash can't keep up with a fast core, so the flash interface inserts wait states, more at higher
clocks and lower supply voltages. Increase them **before** raising the clock, and decrease them
only **after** lowering it; read the register back to confirm the new value took effect
(exercise 01). Getting this wrong works on the bench at room temperature and fails on a cold
morning. Prefetch and the instruction cache (ART accelerator on STM32F4) hide most of the cost.

### 3.5 Reset causes
A reset-status register records why the chip reset. Read it once at boot, log it, then clear it,
because the flags are sticky. On many parts every internal reset also drives the reset pin, so
the pin flag accompanies the real cause and has to be tested last (exercise 05). Watchdog and
brown-out counts are the most useful field statistics a device can report.

### 3.6 Bootloaders
A bootloader validates an application before jumping to it: not erased, a stack pointer inside
RAM, a reset vector inside the image with the Thumb bit, an aligned vector table, and an image
CRC. The jump disables interrupts, stops SysTick, clears every NVIC enable and pending bit, sets
VTOR, re-enables interrupts, loads MSP and branches (exercise 04). With two slots (A/B), an
update is written to the inactive slot, booted on trial, and kept only if the application
confirms it; otherwise the bootloader rolls back (exercise 06). Never trust a header field before
it's validated: a corrupted size must not send the CRC loop past the end of the slot.

## 4. Pitfalls and UB

| Mistake | Consequence |
|---|---|
| reset handler address without bit 0 set | hard fault on the first instruction |
| waiting for the crystal's ready flag without a timeout | hangs forever on a board with a bad crystal |
| switching to the PLL before raising wait states | random hard faults, worse when cold or at low voltage |
| assuming a timer runs at the APB clock | PWM and timeouts off by a factor of 2 |
| using floating point before the FPU is enabled | UsageFault (NOCP) at start-up |
| reset cause decoded with the pin flag first | every reset logged as "reset pin" |
| reset flags never cleared | old causes reported forever |
| bootloader jump without clearing NVIC and SysTick | the bootloader's interrupt fires into the application |
| VTOR set to an under-aligned address | the core indexes the wrong table entries |
| trusting an image header before checking it | out-of-bounds reads, booting a corrupt image |
| C code running after MSP is changed | the compiler's stack frame vanishes underneath it |

## 5. MISRA / CERT lens

- MISRA C forbids relying on unspecified initialisation order and limits language extensions;
  startup code that needs extensions (attributes, inline assembly) should be isolated in a small
  module, documented, and reviewed as a deviation.
- Functional-safety standards expect start-up self-tests (clock plausibility, RAM and flash
  checks) and recorded reset causes. A bootloader that verifies integrity before execution is
  the standard pattern for secure and safe boot.
- **CERT C:** ARR38-C (don't form out-of-bounds reads from untrusted lengths, such as an image
  header's size) and EXP39-C (don't access an object through an incompatible type: read headers
  with `memcpy`).

## 6. Interview questions

1. **[CORE]** What happens on a Cortex-M between reset and `main`?
   <details><summary>Answer</summary>

   The core loads SP from vector table word 0 and PC from word 1, and starts the reset handler on
   the internal oscillator. The startup code copies `.data`, zeroes `.bss`, runs `SystemInit`
   (FPU, VTOR, clocks and flash wait states), calls constructors from `.init_array`, then `main`.
   </details>
2. How do you bring up a PLL safely?
   <details><summary>Answer</summary>

   Enable the crystal and wait for ready with a timeout (fall back to the internal oscillator and
   report it). Configure M, N, P, Q within their ranges and enable the PLL; wait for lock. Raise
   flash wait states and read them back, set bus prescalers, switch SYSCLK and confirm the switch
   status. Update the variable that holds the core clock frequency.
   </details>
3. Why do flash wait states exist, and in what order do you change them?
   <details><summary>Answer</summary>

   Flash access time is longer than a fast clock period, so the controller stalls the core for
   extra cycles. Raise the wait states before increasing the clock and lower them after
   decreasing it, so flash is never read faster than it can deliver.
   </details>
4. **[CORE]** How does a bootloader jump to an application?
   <details><summary>Answer</summary>

   Validate the image (SP in RAM, reset vector in the image with bit 0 set, CRC, alignment).
   Disable interrupts, stop SysTick, disable and clear pending NVIC interrupts, de-initialise used
   peripherals, set VTOR to the application's table, re-enable interrupts, load MSP from word 0,
   and branch to word 1, the last two in assembly.
   </details>
5. How do you make firmware updates safe against power loss?
   <details><summary>Answer</summary>

   Write the new image to an inactive slot (or a staging area), verify its CRC or signature, and
   switch only by updating a small record atomically. Boot the new image on trial and keep it only
   once it confirms that it works; after a few unconfirmed boots, roll back to the old slot.
   </details>
6. How do you find out why a device rebooted?
   <details><summary>Answer</summary>

   Read the reset-status register at boot, decode it from the most specific cause to the least
   (watchdogs and software before power-on, pin last), log it, and clear the flags. Combine it
   with a crash record kept in no-init RAM for the details of a fault.
   </details>
7. Why might a timer run at twice the frequency you calculated?
   <details><summary>Answer</summary>

   On STM32 parts the timer clock is doubled when its APB prescaler isn't 1, so a timer on a
   42 MHz APB1 bus counts at 84 MHz. Always derive timer settings from the timer kernel clock.
   </details>
8. Do C constructors and destructors run on a microcontroller?
   <details><summary>Answer</summary>

   Constructors do, if the startup code calls the `.init_array` entries (newlib's
   `__libc_init_array` does this). Destructors only run on `exit` or a return from `main`, which
   bare-metal firmware normally never does.
   </details>

## 7. Exercises

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | implement | [Flash wait states, and the order of a clock change](exercises/01_warmup_flash_wait_states/README.md) |
| 02 | warm-up | predict the output | [What runs before and after `main`](exercises/02_warmup_predict_init_order/README.md) |
| 03 | core | implement | [Find a PLL configuration for a target clock](exercises/03_core_pll_config/README.md) |
| 04 | core | implement | [A bootloader that checks the application before jumping to it](exercises/04_core_bootloader_jump/README.md) |
| 05 | core | find the bug | [Every reset is "the reset button"](exercises/05_core_find_bug_reset_cause/README.md) |
| 06 | core | implement | [Pick a firmware slot: A/B images with rollback](exercises/06_core_ab_slot_select/README.md) |
| 07 | interview | quiz | [Boot, clocks and bootloaders](exercises/07_interview_boot_quiz/README.md) |

```sh
cmake --preset asan-ubsan && cmake --build --preset asan-ubsan
ctest --preset asan-ubsan -L exercise -R _02_boot --output-on-failure
```

## 8. Further reading

- Joseph Yiu, *The Definitive Guide to ARM Cortex-M3 and Cortex-M4 Processors*, 3rd ed. (Newnes,
  2014): the material on the reset sequence, the vector table and VTOR, and exceptions.
- Arm, *ARMv7-M Architecture Reference Manual* (free): reset behaviour, the vector table and
  VTOR alignment.
- STMicroelectronics, *RM0090 reference manual* (free): the reset and clock control (RCC) chapter
  (PLL ranges, reset flags, timer clock doubling) and the embedded flash interface (wait states).
- STMicroelectronics, application note *AN2606: STM32 microcontroller system memory boot mode*
  (free): how the built-in bootloader is entered and what it expects.
- MCUboot documentation (free, docs.mcuboot.com): image headers, slot swapping, trial boots and
  image confirmation.
