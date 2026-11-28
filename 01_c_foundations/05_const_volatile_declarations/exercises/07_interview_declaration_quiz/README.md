# 07 · Interview · Quiz: read these declarations

**Type:** quiz · **Time:** 10 min

Match each declaration to its meaning. Write one line per declaration in
[`answer.txt`](answer.txt), formatted like `1 x`, where `x` is the letter of the meaning.

| # | Declaration |
|---|---|
| 1 | `int *a[8];` |
| 2 | `int (*a)[8];` |
| 3 | `int (*f)(void);` |
| 4 | `int *f(void);` |
| 5 | `void (*handlers[4])(uint32_t);` |
| 6 | `uint8_t (*get_buf(void))[64];` |
| 7 | `void (*signal(int sig, void (*fn)(int)))(int);` |
| 8 | `const char *const names[3];` |

| Letter | Meaning |
|---|---|
| a | function taking no arguments, returning a pointer to an array of 64 `uint8_t` |
| b | array of 8 pointers to `int` |
| c | array of 3 const pointers to const `char` |
| d | pointer to a function taking no arguments and returning `int` |
| e | pointer to an array of 8 `int` |
| f | function taking an `int` and a pointer to a function (`int` → `void`), returning a pointer to a function (`int` → `void`) |
| g | function taking no arguments and returning a pointer to `int` |
| h | array of 4 pointers to functions taking `uint32_t` and returning `void` |

<details><summary>Hint 1: the spiral / right-left rule</summary>

Start at the name. Go right as far as you can (arrays `[]`, calls `()`), until you hit a `)`
or the end. Then go left (pointers `*`, qualifiers). Jump out of the parentheses and repeat.
</details>
<details><summary>Hint 2</summary>

`[]` and `()` bind tighter than `*`. That's why `int *a[8]` is an array (of pointers), and the
parentheses in `int (*a)[8]` make `a` a pointer first.
</details>
<details><summary>Hint 3</summary>

For 7, find the name `signal`. It's followed by `(...)`, so it's a function. Its result is
`*`, a pointer, to `(int)` (a function taking int) returning `void`. Real code writes
`typedef void (*sighandler_t)(int); sighandler_t signal(int, sighandler_t);`.
</details>

## Follow-ups
- Rewrite 5, 6 and 7 with `typedef`s so they're readable. Which style does MISRA prefer?
- Where would the array in 8 be placed on an MCU, and why does the second `const` matter for
  that? (Without it the pointer array must be in RAM. See `03_memory_deep_dive/01_storage_layout`.)
