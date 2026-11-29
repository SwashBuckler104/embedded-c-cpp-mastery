# 01 · Warm-up · Quiz: which barrier?

**Type:** quiz · **Time:** 10 min

For each situation on a Cortex-M (or, where stated, a multicore Cortex-A), name the weakest
barrier that is architecturally required. Answer with one of: `none`, `compiler`, `dmb`, `dsb`,
`isb`, `dsb+isb`.

| # | Situation |
|---|---|
| 1 | A DMA descriptor is written to normal RAM, then the DMA engine's doorbell register is written: the descriptor must be visible to the engine first. |
| 2 | An interrupt handler clears its peripheral's interrupt flag as its last action: the write must reach the peripheral before the exception returns. |
| 3 | The MPU has just been enabled: the next instruction must already run under the new permissions. |
| 4 | CPACR has just been written to enable the FPU: the next instruction is a floating-point one. |
| 5 | All outstanding memory accesses must complete before the core enters sleep with `WFI`. |
| 6 | Single core: keep the compiler from moving accesses to a variable shared with an ISR out of a section where interrupts are disabled. |
| 7 | Code has just been copied into RAM, and the next instruction jumps to it. |
| 8 | `MSR CONTROL` has just switched Thread mode to the process stack: the next instruction must use it. |
| 9 | Multicore Cortex-A: data is published with a C11 release store and read after a C11 acquire load. Which extra barrier must you write? |
| 10 | A variable is written and then read back by the same thread, with no other observer. |

Write one line per situation in [`answer.txt`](answer.txt), formatted like `1 dmb`.

<details><summary>Hint 1</summary>

DMB orders memory accesses relative to each other. DSB also waits for them to complete before any
later instruction executes. ISB flushes the pipeline so later instructions are fetched again, in
the new context (MPU, FPU, CONTROL, freshly written code).
</details>
<details><summary>Hint 2</summary>

C11 atomics with release/acquire already make the compiler emit the barriers the CPU needs. A
compiler barrier emits no instruction at all: it only constrains the compiler, which is all a
single-core ISR handshake needs once the interrupt mask is right.
</details>
