# 07 · Interview · Quiz: linkage and storage duration

**Type:** quiz · **Time:** 10 min

For each declaration in this C file, give its **linkage** (`none`, `internal`, `external`) and
**storage duration** (`automatic` or `static`). Write `<n> <linkage> <storage>` per line in
[`answer.txt`](answer.txt), e.g. `9 none automatic`.

```c
/* file scope */
int a;                        /* 1 */
static int b;                 /* 2 */
extern int c;                 /* 3 */
const int d = 1;              /* 4  (this is C, not C++) */
static const int k = 2;       /* 5 */

void f(void) {
    int e;                    /* 6 */
    static int h;             /* 7 */
    extern int a;             /* 8 */
}
```

<details><summary>Hint 1</summary>

Every file-scope object has static storage duration. Block-scope objects are automatic unless
declared `static` or `extern`.
</details>
<details><summary>Hint 2</summary>

`static` means two different things: at file scope it gives *internal linkage*, and at block
scope it gives *static storage* with no linkage.
</details>
<details><summary>Hint 3</summary>

C and C++ differ for 4: in C++ a namespace-scope `const` variable has internal linkage by
default. In C it has external linkage.
</details>

## Follow-ups
- Which of these occupy space in `.bss`, `.data`, `.rodata`, or nowhere?
- What does the linker do with `int a;` appearing in two `.c` files under GCC 9 vs GCC 10?
