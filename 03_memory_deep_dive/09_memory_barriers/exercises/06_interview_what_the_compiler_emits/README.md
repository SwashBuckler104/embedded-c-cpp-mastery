# 06 · Interview · Quiz: what does the compiler emit for C11 atomics?

**Type:** quiz · **Time:** 15 min

For each operation on an `atomic_int`, write the instructions an optimising compiler emits,
ignoring address calculation and the return. These were checked with GCC 10 for Cortex-M4
(`-mcpu=cortex-m4 -mthumb -O2`), Clang 14 for AArch64, and GCC 11 and Clang 14 for x86-64.

Write the mnemonics in order, separated by `, `, including a barrier's option where it has one
(`dmb ish`). Write `none` if no instruction is needed.

| # | Target | Operation |
|---|---|---|
| 1 | Cortex-M4 | `atomic_load_explicit(&x, memory_order_relaxed)` |
| 2 | Cortex-M4 | `atomic_load_explicit(&x, memory_order_acquire)` |
| 3 | Cortex-M4 | `atomic_store_explicit(&x, v, memory_order_release)` |
| 4 | Cortex-M4 | `atomic_store_explicit(&x, v, memory_order_seq_cst)` |
| 5 | Cortex-M4 | `atomic_thread_fence(memory_order_seq_cst)` |
| 6 | AArch64 | `atomic_load_explicit(&x, memory_order_acquire)` |
| 7 | AArch64 | `atomic_store_explicit(&x, v, memory_order_release)` |
| 8 | AArch64 | `atomic_thread_fence(memory_order_acquire)` |
| 9 | x86-64 | `atomic_load_explicit(&x, memory_order_acquire)` |
| 10 | x86-64 | `atomic_store_explicit(&x, v, memory_order_release)` |
| 11 | x86-64 | `atomic_store_explicit(&x, v, memory_order_seq_cst)` |
| 12 | any | `atomic_signal_fence(memory_order_seq_cst)` |

Format example: `3 dmb ish, str`. Check your answers yourself with `-S` (see the lesson).

<details><summary>Hint 1</summary>

Armv7 has no load-acquire or store-release instructions, so acquire is "load, then barrier" and
release is "barrier, then store". AArch64 has dedicated ones: `ldar` and `stlr`.
</details>
<details><summary>Hint 2</summary>

x86-64 is strongly ordered (TSO): ordinary loads already have acquire semantics and ordinary
stores release semantics. Only store-then-load ordering needs more, so a seq_cst store uses an
implicitly locked exchange.
</details>
