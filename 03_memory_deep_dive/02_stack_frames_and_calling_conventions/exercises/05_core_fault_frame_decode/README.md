# 05 · Core · Decode a Cortex-M fault: the stacked frame and the CFSR

**Type:** implement · **Time:** 30-40 min

When a Cortex-M takes an exception, the hardware pushes a frame onto the stack that was in use
and puts a magic **EXC_RETURN** value in LR. A HardFault handler that decodes them can log
*where* the fault happened (the stacked PC) and *why* (the Configurable Fault Status Register),
which turns a dead board into a bug report.

```
 frame (lowest address first):        EXC_RETURN (ARMv7-M):
   +0x00 r0                             0xFFFFFFF1  return to Handler mode, MSP, basic frame
   +0x04 r1                             0xFFFFFFF9  return to Thread mode,  MSP, basic frame
   +0x08 r2                             0xFFFFFFFD  return to Thread mode,  PSP, basic frame
   +0x0C r3                             0xFFFFFFE1/E9/ED  the same with an extended (FP) frame
   +0x10 r12                            bit 2 = 1: PSP was in use; bit 3 = 1: Thread mode;
   +0x14 lr   (caller's return address) bit 4 = 0: extended frame (adds s0-s15, FPSCR, reserved)
   +0x18 pc   (the faulting instruction)
   +0x1C xPSR (bit 9 = 1: the hardware added 4 bytes of padding to align the frame to 8)
   basic frame 0x20 bytes, extended 0x68
```

The interrupted code's stack pointer was `frame + frame size + (xPSR bit 9 ? 4 : 0)`.

```c
typedef struct {
    uint32_t r0, r1, r2, r3, r12, lr, pc, xpsr;
    uint32_t frame_addr; /* MSP or PSP, whichever EXC_RETURN says */
    uint32_t sp_before;  /* the interrupted code's SP */
    bool used_psp, thread_mode, fp_frame;
} fault_info_t;

/* Decode using read32 to read target memory. False (out untouched) if exc_return isn't one of the
 * six values above. */
bool fault_decode(uint32_t exc_return, uint32_t msp, uint32_t psp,
                  uint32_t (*read32)(uint32_t addr), fault_info_t *out);

/* The name of the lowest-numbered fault cause bit set in a CFSR value, or "NONE". The address-
 * valid flags MMARVALID (bit 7) and BFARVALID (bit 15) are not causes. */
const char *cfsr_cause(uint32_t cfsr);
```

| Bit | Name | | Bit | Name | | Bit | Name |
|---|---|---|---|---|---|---|---|
| 0 | `IACCVIOL` | | 8 | `IBUSERR` | | 16 | `UNDEFINSTR` |
| 1 | `DACCVIOL` | | 9 | `PRECISERR` | | 17 | `INVSTATE` |
| 3 | `MUNSTKERR` | | 10 | `IMPRECISERR` | | 18 | `INVPC` |
| 4 | `MSTKERR` | | 11 | `UNSTKERR` | | 19 | `NOCP` |
| 5 | `MLSPERR` | | 12 | `STKERR` | | 24 | `UNALIGNED` |
| | | | 13 | `LSPERR` | | 25 | `DIVBYZERO` |

On target, the handler is a few instructions of assembly that test bit 2 of LR, pass MSP or PSP
and LR to a C function like this one, and `read32` is a plain pointer dereference.

```sh
ctest --preset debug -L exercise -R fault_frame_decode --output-on-failure
```

<details><summary>Hint 1</summary>

Validate EXC_RETURN first: compare against the six legal values, or check that bits 31-5 are all
ones apart from bit 4 and that the low nibble is 1, 9 or D.
</details>
<details><summary>Hint 2</summary>

Thread mode with MSP (`0xFFFFFFF9`) is normal on a bare-metal system without an RTOS. With an
RTOS, tasks run on PSP, and a fault in a task gives `0xFFFFFFFD`.
</details>
<details><summary>Hint 3</summary>

A stacking fault (`MSTKERR`, `STKERR`) means the frame itself couldn't be pushed, usually a stack
overflow, and the frame contents can't be trusted.
</details>
