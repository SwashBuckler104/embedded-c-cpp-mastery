# 07 · Interview · Quiz: what does each build flag do?

**Type:** quiz · **Time:** 10 min

Interviewers like to ask "what flags do you build firmware with, and why?". Match each flag
with its effect.

| # | Flag |
|---|---|
| 1 | `-O0` |
| 2 | `-Og` |
| 3 | `-O2` |
| 4 | `-Os` |
| 5 | `-g` |
| 6 | `-ffunction-sections -fdata-sections -Wl,--gc-sections` |
| 7 | `-fno-common` |
| 8 | `-fstack-protector-strong` |
| 9 | `-D_FORTIFY_SOURCE=2` (with optimisation) |
| 10 | `-flto` |
| 11 | `-fno-strict-aliasing` |
| 12 | `-fwrapv` |
| 13 | `-Werror` |
| 14 | `-fsanitize=address,undefined` |

Effects:

- **a**: optimise for size, a common default for flash-limited MCUs
- **b**: makes signed overflow wrap (defined as two's complement) instead of being UB
- **c**: puts each function and object in its own section, so the linker can discard unreferenced ones
- **d**: no optimisation: every variable lives in memory, best for stepping, slowest code
- **e**: emits debug information (symbols, line tables) without changing the generated code
- **f**: inserts canaries in functions with local arrays, to detect stack buffer overflows at return
- **g**: optimise across translation units at link time
- **h**: run-time checks for memory errors and undefined behaviour, roughly 2x slower and more RAM
- **i**: optimisations that keep debugging reasonable
- **j**: makes every warning a build failure
- **k**: tentative definitions (`int x;` in two files) become multiple-definition link errors
- **l**: replaces some libc calls with checked versions when the buffer size is known at compile time
- **m**: tells the compiler that pointers of different types may alias, disabling type-based alias analysis
- **n**: standard optimisation level for release builds

Write one line per flag in [`answer.txt`](answer.txt), formatted like `1 d`. The test stores
hashes, so it won't reveal the answers.

<details><summary>Hint 1</summary>

`-g` and the optimisation level are independent: you can (and should) keep `-g` in release
builds, and strip or keep the symbols separately.
</details>
<details><summary>Hint 2</summary>

`-fno-common` has been GCC's default since version 10. Older code that defined `int x;` in a
header suddenly fails to link.
</details>
<details><summary>Hint 3</summary>

`-fno-strict-aliasing` (the Linux kernel uses it) and `-fwrapv` turn specific kinds of UB into
defined behaviour, at some cost in optimisation.
</details>
