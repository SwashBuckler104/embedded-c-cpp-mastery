# 02 · Warm-up · Quiz: calling conventions on x86-64 and Cortex-M

**Type:** quiz · **Time:** 10 min

To read a listing, you need to know where arguments arrive and where results go. Answer for the
**System V x86-64 ABI** (Linux) and the **AAPCS** (32-bit Arm, Cortex-M), for integer and pointer
arguments. Use lower-case register names (`rdi`, `r0`, `stack`, ...).

| # | Question |
|---|---|
| 1 | SysV: first argument |
| 2 | SysV: second argument |
| 3 | SysV: return value |
| 4 | SysV: seventh argument |
| 5 | AAPCS: first argument |
| 6 | AAPCS: fourth argument |
| 7 | AAPCS: fifth argument |
| 8 | AAPCS: return value (32-bit) |
| 9 | AAPCS: holds the return address after a `bl` |
| 10 | AAPCS: how many bytes the stack pointer must be aligned to at a public function call |
| 11 | SysV: same question |
| 12 | AAPCS: is `r4` caller-saved or callee-saved? (answer `caller` or `callee`) |

Write one line per question in [`answer.txt`](answer.txt), formatted like `1 rdi`.

<details><summary>Hint 1</summary>

SysV passes six integer arguments in registers: `rdi, rsi, rdx, rcx, r8, r9`. AAPCS passes four:
`r0-r3`.
</details>
<details><summary>Hint 2</summary>

Both conventions return a 32- or 64-bit integer in the first argument register's role: `rax` on
x86-64, `r0` on Arm.
</details>
<details><summary>Hint 3</summary>

AAPCS: `r0-r3` and `r12` may be clobbered by a callee (caller-saved), and `r4-r11` must be
preserved (callee-saved). Stack alignment at public interfaces is 8 bytes on AAPCS and 16 bytes on
SysV x86-64.
</details>
