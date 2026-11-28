# 06 · Interview · Decode a Cortex-M HardFault

**Type:** implement · **Time:** 30-40 min

"Your device resets with a HardFault in the field. How do you find out why?" A strong answer is
a fault handler that saves the stacked registers and the fault status registers to RAM that
survives the reset, plus a host tool that decodes them. Write the decoder.

On exception entry, a Cortex-M3/M4/M7 pushes eight words onto the active stack. The System
Control Block holds the reasons:

```c
typedef struct { uint32_t r0, r1, r2, r3, r12, lr, pc, xpsr; } exc_frame_t;  /* stacked by hardware */
typedef struct { uint32_t cfsr, hfsr, mmfar, bfar; } fault_regs_t;           /* SCB->CFSR, HFSR, MMFAR, BFAR */

#define FAULT_MAX_REASONS 20
typedef struct {
    const char *reasons[FAULT_MAX_REASONS];  /* names of set bits, in the order below */
    size_t count;
    bool has_fault_address;
    uint32_t fault_address;                 /* MMFAR if MMARVALID, else BFAR if BFARVALID */
    uint32_t pc, lr;                        /* from the frame */
    bool thumb_bit_clear;                   /* xPSR bit 24 (T) == 0: the INVSTATE classic */
} fault_report_t;

void decode_fault(const fault_regs_t *regs, const exc_frame_t *frame, fault_report_t *out);
```

Bits to decode, **in this order**:

| Register | Bit | Name | Meaning |
|---|---|---|---|
| HFSR | 30 | `FORCED` | a configurable fault escalated to HardFault |
| HFSR | 1 | `VECTTBL` | bus fault reading the vector table |
| CFSR | 0 | `IACCVIOL` | MPU: instruction fetch from a forbidden region |
| CFSR | 1 | `DACCVIOL` | MPU: data access violation |
| CFSR | 3 | `MUNSTKERR` | MPU fault on exception return unstacking |
| CFSR | 4 | `MSTKERR` | MPU fault on exception entry stacking |
| CFSR | 8 | `IBUSERR` | bus error on instruction fetch |
| CFSR | 9 | `PRECISERR` | precise data bus error (BFAR valid if BFARVALID) |
| CFSR | 10 | `IMPRECISERR` | imprecise data bus error (the stacked PC is *after* the culprit) |
| CFSR | 11 | `UNSTKERR` | bus fault on unstacking |
| CFSR | 12 | `STKERR` | bus fault on stacking (often a stack overflow) |
| CFSR | 16 | `UNDEFINSTR` | undefined instruction |
| CFSR | 17 | `INVSTATE` | invalid state, usually a branch to an address with bit 0 clear |
| CFSR | 18 | `INVPC` | invalid EXC_RETURN value |
| CFSR | 19 | `NOCP` | coprocessor (FPU) used while disabled |
| CFSR | 24 | `UNALIGNED` | unaligned access trapped (`UNALIGN_TRP` set) |
| CFSR | 25 | `DIVBYZERO` | integer divide by zero (`DIV_0_TRP` set) |

`MMARVALID` (CFSR bit 7) and `BFARVALID` (bit 15) aren't reasons: they say whether MMFAR or
BFAR holds a meaningful address.

## Follow-ups
- How does the handler know whether the frame is on MSP or PSP? (Bit 2 of the EXC_RETURN value
  in LR on entry.)
- Why can't you trust the stacked PC for an imprecise bus fault?
- What do you save, where, so it survives a reset?

<details><summary>Hint 1</summary>

A table of `{register selector, bit, name}` in the order above, walked once, keeps the decoder
short and the order right.
</details>
<details><summary>Hint 2</summary>

`MMFAR` takes priority: check `cfsr & (1u << 7)` first, then `cfsr & (1u << 15)`.
</details>
<details><summary>Hint 3</summary>

`thumb_bit_clear` is `(frame->xpsr & (1u << 24)) == 0`. Combined with `INVSTATE`, it usually
means a call through a function pointer whose value is even (or NULL).
</details>
