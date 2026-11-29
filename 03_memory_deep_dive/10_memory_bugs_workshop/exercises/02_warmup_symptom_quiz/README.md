# 02 · Warm-up · Quiz: name the bug from its symptom

**Type:** quiz · **Time:** 10 min

For each symptom, name the most likely bug class from this list: `overflow`, `use-after-free`,
`double-free`, `uninitialised`, `leak`, `dangling-stack`, `stack-overflow`, `misaligned`. For the
last question, name a tool.

| # | Symptom |
|---|---|
| 1 | A variable in `.bss` changes whenever the array declared just before it is written. |
| 2 | Free heap shrinks by the same amount every time a request fails, and never recovers. |
| 3 | A struct returned by pointer from a function holds garbage that differs from run to run; the struct was a local variable of that function. |
| 4 | Valgrind: "Conditional jump or move depends on uninitialised value(s)". |
| 5 | glibc aborts with "free(): double free detected in tcache 2". |
| 6 | A HardFault in a deeply nested call path, with STKERR set in the CFSR. |
| 7 | A UsageFault with UNALIGNED set, reading a `uint32_t` at offset 1 of a received byte buffer. |
| 8 | A message read from a pool slot has been overwritten by the next message that arrived. |
| 9 | A debug heap reports a damaged canary when a block is freed. |
| 10 | Which tool finds reads of uninitialised heap memory in a GCC build? (ASan doesn't.) |

Write one line per symptom in [`answer.txt`](answer.txt), formatted like `1 overflow`.

<details><summary>Hint 1</summary>

A pool slot is just memory with an owner. Reading a slot after giving it back is a use after free,
even with no `malloc` anywhere.
</details>
<details><summary>Hint 2</summary>

Clang has MemorySanitizer for uninitialised reads; with GCC the usual tool is Valgrind's default
tool, Memcheck.
</details>
