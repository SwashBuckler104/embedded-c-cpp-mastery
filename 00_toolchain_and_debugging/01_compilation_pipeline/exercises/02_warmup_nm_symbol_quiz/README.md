# 02 · Warm-up · Quiz: predict what `nm` prints

**Type:** quiz · **Time:** 10 min

`nm` lists the symbols in an object file with a one-letter type. Upper case means global
(external linkage), lower case means local (`static`):

| Letter | Meaning |
|---|---|
| `T` / `t` | code in `.text` |
| `D` / `d` | initialised data in `.data` |
| `B` / `b` | zero-initialised data in `.bss` |
| `R` / `r` | read-only data in `.rodata` |
| `U` | undefined: used here, defined in another object |

Predict the letter for each numbered symbol in [`subject.c`](subject.c), compiled with
`gcc -std=c17 -O0 -c subject.c` (GCC and Clang agree on every one). Write one line per symbol
in [`answer.txt`](answer.txt): the number, the section letter, then `global` (upper case in
`nm`), `local` (lower case) or `undefined` (for `U`). For example, `1 t local` means `t`, and
`7 u undefined` means `U`. (The answer check ignores case, hence the extra word.) Then check
yourself for real:

```sh
cd 00_toolchain_and_debugging/01_compilation_pipeline/exercises/02_warmup_nm_symbol_quiz
gcc -std=c17 -O0 -c subject.c -o /tmp/subject.o && nm /tmp/subject.o
```

| # | Symbol |
|---|---|
| 1 | `rx_count` |
| 2 | `baud` |
| 3 | `s_state` |
| 4 | `s_trim` |
| 5 | `kCrcPoly` |
| 6 | `kName` |
| 7 | `board_led` |
| 8 | `g_ticks` |
| 9 | `banner` (the pointer itself) |
| 10 | `set_state` |
| 11 | `uart_isr` |
| 12 | `uart_trim` |
| 13 | `calls` (the `static` local inside `uart_trim`) |

<details><summary>Hint 1</summary>

`static` at file scope makes a symbol local (lower case). A `static` local variable is also
stored in `.data` or `.bss`, and gets a decorated local name such as `calls.0`.
</details>
<details><summary>Hint 2</summary>

`const` objects go to `.rodata`. But `banner` is a *non-const pointer* to a string literal: the
pointer is initialised data, and only the literal it points at is read-only.
</details>
<details><summary>Hint 3</summary>

An `extern` declaration produces a symbol only if the code actually uses it. Then it's `U`.
</details>
