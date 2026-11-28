# 06 · Interview · Quiz: memory orders

**Type:** quiz · **Time:** 10-15 min

Answer `true` or `false`. Write `<n> <answer>` per line in [`answer.txt`](answer.txt).

| # | Statement |
|---|---|
| 1 | `memory_order_relaxed` operations are still atomic: no tearing, and read-modify-writes don't lose updates. |
| 2 | Every atomic object has a single total *modification order* that all threads agree on, even with relaxed operations. |
| 3 | A release store, plus an acquire load that reads the value it stored, creates a happens-before relationship. |
| 4 | A release store to atomic `a` synchronises with an acquire load of a *different* atomic `b`. |
| 5 | In the store-buffering test (`x=1; r1=y` ‖ `y=1; r2=x`), `r1 == r2 == 0` is allowed with release/acquire. |
| 6 | In the same test, `r1 == r2 == 0` is allowed with seq_cst. |
| 7 | On x86-64, an acquire load compiles to a plain `MOV`. |
| 8 | On x86-64, a seq_cst store compiles to a plain `MOV`. |
| 9 | On a single-core Cortex-M, acquire/release still matter because they constrain *compiler* reordering. |
| 10 | `compare_exchange_weak` may fail even when the current value equals the expected value. |
| 11 | `atomic_thread_fence(memory_order_release)` followed by a relaxed store gives that store release-like ordering for the writes before the fence. |
| 12 | `volatile` reads in one thread synchronise with `volatile` writes in another. |

<details><summary>Hint 1</summary>

Ordering is about *other* memory accesses. Atomicity is about the object itself.
</details>
<details><summary>Hint 2</summary>

x86 keeps loads and stores in order except store→load (the store buffer). Which ordering needs
to forbid exactly that?
</details>
<details><summary>Hint 3</summary>

Look at [`../../examples/store_buffering_litmus.cpp`](../../examples/store_buffering_litmus.cpp)'s
output on your machine.
</details>
