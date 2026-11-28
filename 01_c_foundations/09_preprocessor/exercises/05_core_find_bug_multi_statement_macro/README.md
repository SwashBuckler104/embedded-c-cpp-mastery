# 05 · Core · Find the bug: the fault counter that counts everything

**Type:** find the bug · **Time:** 10 min

A battery monitor reports faults through a macro that logs the fault and bumps a counter:

```c
#define REPORT_FAULT(code)  log_fault(code); g_fault_count++
```

The diagnostics page shows a fault count that rises with every battery sample, even though
the log shows no faults at all. The code in [`exercise.c`](exercise.c) builds cleanly and the
indentation looks right. GCC did warn about it once, but someone silenced that warning to get
the build through, and Clang never warned at all. Fix it properly (remove the pragma too),
without changing how callers use the macro.

<details><summary>Hint 1</summary>

Read the warning that was silenced: GCC's `-Wmultistatement-macros` is "macro expands to
multiple statements". Then expand `if (mv < LOW_MV) REPORT_FAULT(FAULT_LOW);` by hand. How many statements does the `if`
control?
</details>
<details><summary>Hint 2</summary>

Only `log_fault(code);` is inside the `if`. `g_fault_count++` runs unconditionally.
</details>
<details><summary>Hint 3</summary>

Wrap multi-statement macros in `do { ... } while (0)`. That makes one statement that still needs
the trailing `;`, and works with an unbraced `if`/`else`. Braces `{ ... }` alone would break
`if (x) MACRO(); else ...`. Better still, make it a function.
</details>
