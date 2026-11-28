# 07 · Interview · Quiz: sanitizer and Valgrind trade-offs

**Type:** quiz · **Time:** 10 min

True or false, for GCC/Clang sanitizers and Valgrind Memcheck on x86-64 Linux?

| # | Statement |
|---|---|
| 1 | ASan and TSan can be enabled together in one build. |
| 2 | ASan and UBSan are commonly enabled together in one build. |
| 3 | ASan typically slows a program down by roughly 2x and uses noticeably more memory. |
| 4 | Valgrind Memcheck needs the program to be recompiled with special flags. |
| 5 | Valgrind Memcheck typically slows a program down by 10-50x. |
| 6 | MemorySanitizer gives reliable results even if some linked libraries weren't built with it. |
| 7 | ASan detects reads of uninitialised heap memory. |
| 8 | A clean sanitizer run proves the code has no memory errors. |
| 9 | Sanitizers can run directly on a Cortex-M microcontroller. |
| 10 | Host-testing the hardware-independent firmware logic under sanitizers is a common embedded practice. |
| 11 | TSan can detect a data race even if, in that particular run, the racing accesses didn't actually corrupt anything. |
| 12 | An optimised build can make ASan miss a bug, because the optimiser deleted the faulty access. |

Write one line per statement in [`answer.txt`](answer.txt), formatted like `1 false`.

<details><summary>Hint 1</summary>

ASan, TSan and MSan each need their own shadow memory layout, so at most one of them per build.
UBSan's checks are inline and combine with any of them.
</details>
<details><summary>Hint 2</summary>

Valgrind runs your unmodified binary on a synthetic CPU, which is why it needs no rebuild and is
so slow. MSan, by contrast, must see every write: uninstrumented code produces false reports.
</details>
<details><summary>Hint 3</summary>

TSan reasons about happens-before relationships, not observed corruption. Every sanitizer only
checks the paths a particular run actually executed, as compiled in that build.
</details>
