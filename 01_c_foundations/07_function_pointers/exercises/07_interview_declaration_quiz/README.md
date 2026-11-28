# 07 · Interview · Quiz: read function pointer declarations

**Type:** quiz · **Time:** 10 min

For each declaration, pick the matching description. Write one line per declaration in
[`answer.txt`](answer.txt), formatted like `1 c`. The test stores hashes, so it won't reveal
the answers.

| # | Declaration |
|---|---|
| 1 | `int (*fp)(int);` |
| 2 | `int *fp(int);` |
| 3 | `void (*handlers[4])(void);` |
| 4 | `void (*signal(int sig, void (*fn)(int)))(int);` |
| 5 | `int (*(*fp)(void))[3];` |
| 6 | `typedef void isr_t(void); isr_t *const vectors[16];` |
| 7 | `uint8_t (*buf_ptr)[64];` |
| 8 | `const char *(*name_of)(int);` |

Descriptions:

- **a**: a pointer to an array of 64 `uint8_t`
- **b**: an array of 4 pointers to functions taking nothing and returning nothing
- **c**: a function taking `int` and returning a pointer to `int`
- **d**: a pointer to a function taking `int` and returning a pointer to `const char`
- **e**: a pointer to a function taking `int` and returning `int`
- **f**: a function taking an `int` and a pointer to a function `(int) -> void`, returning a
  pointer to a function `(int) -> void`
- **g**: an array of 16 constant pointers to functions taking nothing and returning nothing
- **h**: a pointer to a function taking nothing that returns a pointer to an array of 3 `int`

<details><summary>Hint 1</summary>

The "spiral" or "right-left" rule: start at the name, read right while you can (`()` is a
function, `[]` is an array), then left (`*` is a pointer), and jump out of each pair of
parentheses.
</details>
<details><summary>Hint 2</summary>

Without the parentheses around `*fp`, the `()` binds first: `int *fp(int)` declares a
function, not a pointer.
</details>
<details><summary>Hint 3</summary>

Number 4 is the real prototype of the standard `signal()` function. With
`typedef void sighandler_t(int);` it becomes `sighandler_t *signal(int, sighandler_t *);`.
</details>
