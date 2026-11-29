# 01 · Warm-up · Quiz: calling conventions in numbers

**Type:** quiz · **Time:** 10 min

Answer each question with a register name in lower case (`r7`, `lr`, `rdi`), a register range
(`r0-r3`), or a number of bytes or words.

| # | Question |
|---|---|
| 1 | AAPCS (32-bit Arm): which registers carry the first four integer or pointer arguments? |
| 2 | AAPCS: which register carries a 32-bit return value? |
| 3 | AAPCS: which register holds the return address right after a `BL` instruction? |
| 4 | AAPCS: which core registers must a function preserve for its caller (callee-saved)? |
| 5 | AAPCS: to how many bytes must the stack be aligned at a public function call? |
| 6 | System V x86-64: which register carries the first integer or pointer argument? |
| 7 | System V x86-64: to how many bytes must the stack be aligned at a call instruction? |
| 8 | System V x86-64: how many bytes below the stack pointer (the red zone) may a leaf function use without moving it? |
| 9 | Cortex-M: how many words does the hardware push on exception entry with no floating-point context? |
| 10 | Cortex-M4F: how many words does that frame have when it includes floating-point context? |

Write one line per question in [`answer.txt`](answer.txt), formatted like `1 r0-r3`.

<details><summary>Hint 1</summary>

AAPCS: `r0-r3` arguments and scratch, `r4-r11` preserved, `r12` scratch (IP), `r13` SP, `r14` LR,
`r15` PC.
</details>
<details><summary>Hint 2</summary>

The basic exception frame is r0-r3, r12, LR, PC and xPSR. The extended frame adds s0-s15, FPSCR
and one reserved word.
</details>
