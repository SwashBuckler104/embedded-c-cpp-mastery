# 05 · Core · Compute a struct's layout like the compiler does

**Type:** implement · **Time:** 20 min

Interviewers often ask for `sizeof` of a struct on a whiteboard. Turn that skill into code:
given each member's size and alignment, in declaration order, compute every offset, the
struct's alignment and its `sizeof`, using the standard ABI rules. The test checks your result
against real structs with `offsetof` and `sizeof`.

```c
typedef struct { size_t size; size_t align; } member_t;   /* align: power of two */
/* Fills offsets[i]; stores the struct alignment in *struct_align; returns sizeof.
 * n >= 1. */
size_t layout_struct(const member_t *m, size_t n, size_t *offsets, size_t *struct_align);
```

<details><summary>Hint 1</summary>

Keep a running `offset`. Before placing member *i*, round `offset` up to `m[i].align`.
</details>
<details><summary>Hint 2</summary>

The struct's alignment is the maximum member alignment.
</details>
<details><summary>Hint 3</summary>

Finally, round the end offset up to the struct's alignment (tail padding).
</details>
