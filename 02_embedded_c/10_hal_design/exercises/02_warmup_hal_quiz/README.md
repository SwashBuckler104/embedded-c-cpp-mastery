# 02 · Warm-up · Quiz: interfaces, handles and dependency injection in C

**Type:** quiz · **Time:** 10 min

True or false?

| # | Statement |
|---|---|
| 1 | Code outside `filter.c` can declare a variable of type `struct filter` if the header only says `typedef struct filter filter_t;`. |
| 2 | A table of function pointers declared `const` can be placed in flash by the linker. |
| 3 | Calling through a function pointer usually prevents the compiler from inlining the call. |
| 4 | Converting a pointer to a struct into a pointer to its first member (and back) is well-defined in C. |
| 5 | Comparing two unrelated pointers with `<` is well-defined in C. |
| 6 | Dependency injection means a module receives its collaborators (bus, clock, logger) instead of reaching for globals or hardware directly. |
| 7 | Link-time substitution (linking a fake `.c` instead of the real one in the test build) has no run-time cost. |
| 8 | A driver that keeps per-instance state in file-scope `static` variables works correctly with two instances. |
| 9 | A callback registration API should take a `void *` context so the callback can find its own state without globals. |
| 10 | A HAL interface should expose the vendor's register structs so applications can optimise freely. |

Write one line per statement in [`answer.txt`](answer.txt), formatted like `1 false`.

<details><summary>Hint 1</summary>

An incomplete type can be pointed to but not instantiated: its size is unknown outside its
defining file.
</details>
<details><summary>Hint 2</summary>

Exercise 05 is about statement 8. Statement 10 defeats the reason for having a HAL.
</details>
