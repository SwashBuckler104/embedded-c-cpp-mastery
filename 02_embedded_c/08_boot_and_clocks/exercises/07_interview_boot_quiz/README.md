# 07 · Interview · Quiz: boot, clocks and bootloaders

**Type:** quiz · **Time:** 10 min

True or false?

| # | Statement |
|---|---|
| 1 | On a Cortex-M, the hardware loads the initial stack pointer from the first word of the vector table at reset. |
| 2 | The reset handler's address in the vector table must have bit 0 set. |
| 3 | Most Cortex-M microcontrollers start from an internal RC oscillator after reset, and software must start the crystal and the PLL. |
| 4 | When raising the core clock, switch to the faster clock first, then increase the flash wait states. |
| 5 | Global variables with initialisers already hold their values when the reset handler starts. |
| 6 | On bare metal, functions marked `__attribute__((destructor))` usually never run. |
| 7 | A bootloader can start an application by calling its reset handler like a function; VTOR and the stack pointer don't matter. |
| 8 | On a Cortex-M4, the vector table address in VTOR must be aligned to the table size rounded up to a power of two, and at least 128 bytes. |
| 9 | On an STM32F4, a timer on an APB bus divided by 4 runs at twice that bus's clock. |
| 10 | Reading the reset-cause flags at boot without clearing them can make later resets look like the earlier cause. |
| 11 | The FPU must be enabled (CPACR) before any code that may execute floating-point instructions, which can include compiler-generated code in the startup path. |
| 12 | If the external crystal never starts, the hardware detects it and resets the chip automatically, so start-up code can wait for the ready flag without a timeout. |

Write one line per statement in [`answer.txt`](answer.txt), formatted like `1 false`.

<details><summary>Hint 1</summary>

The order of a clock change: [exercise 01](../01_warmup_flash_wait_states/README.md). The checks
and steps before a jump: [exercise 04](../04_core_bootloader_jump/README.md).
</details>
<details><summary>Hint 2</summary>

A clock security system, where present, has to be enabled, and it watches a crystal that has
already started. A crystal that never starts just leaves its ready flag clear.
</details>
