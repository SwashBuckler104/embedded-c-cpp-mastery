# 07 · Interview · Quiz: the Cortex-M exception model

**Type:** quiz · **Time:** 10 min

True or false, for Cortex-M3/M4 (ARMv7-M)?

| # | Statement |
|---|---|
| 1 | With zero-wait-state memory, interrupt entry takes about 12 clock cycles. |
| 2 | Tail-chaining lets the core go straight from one ISR to the next pending one without unstacking and re-stacking the registers. |
| 3 | If a more urgent interrupt arrives while a less urgent one is still being stacked, the core can service the more urgent one first without stacking twice (late arrival). |
| 4 | An ISR must be declared with a special compiler keyword (such as `__interrupt`) because it needs a special return instruction. |
| 5 | Two interrupts with the same preemption priority can nest. |
| 6 | Setting PRIMASK masks NMI and HardFault too. |
| 7 | `BASEPRI = 0` masks all configurable interrupts. |
| 8 | Priority value 0 is the most urgent configurable priority. |
| 9 | With lazy FP stacking, the core reserves space for the FP registers but only saves them if the ISR actually uses the FPU. |
| 10 | Clearing a level-sensitive interrupt's pending bit in the NVIC, without clearing the peripheral's flag, stops it from re-triggering. |
| 11 | Writing a 1 to a bit of `NVIC_ICER` disables that interrupt without a read-modify-write. |
| 12 | If thread mode uses the process stack (PSP), the hardware pushes the exception frame onto the PSP, and the handler itself then runs on the MSP. |

Write one line per statement in [`answer.txt`](answer.txt), formatted like `1 true`.

<details><summary>Hint 1</summary>

The hardware saves r0-r3, r12, lr, pc and xPSR, so an AAPCS-compliant C function is a valid
handler, and the return is a normal `bx lr` with a magic `EXC_RETURN` value in `lr`.
</details>
<details><summary>Hint 2</summary>

PRIMASK raises the execution priority to 0. NMI (-2) and HardFault (-1) have fixed, more urgent
priorities. BASEPRI 0 means "BASEPRI disabled".
</details>
<details><summary>Hint 3</summary>

A level-sensitive source re-asserts the interrupt as long as the peripheral's condition holds. You
must clear the cause at the peripheral.
</details>
