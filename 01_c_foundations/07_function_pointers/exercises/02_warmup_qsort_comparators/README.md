# 02 · Warm-up · Comparators for `qsort` and `bsearch`

**Type:** implement · **Time:** 15 min

`qsort` and `bsearch` are the standard library's callback APIs: you pass a comparator that
receives two `const void *` and returns negative, zero or positive. Write three comparators
and a lookup helper:

```c
typedef struct { uint16_t id; int32_t priority; const char *name; } task_info_t;

int cmp_i32_asc(const void *a, const void *b);         /* int32_t, ascending */
int cmp_task_by_priority_desc(const void *a, const void *b);  /* highest priority first, ties by id ascending */
int cmp_task_by_id(const void *a, const void *b);      /* id ascending */
const task_info_t *find_task(const task_info_t *sorted_by_id, size_t n, uint16_t id); /* bsearch */
```

## Constraints
- **Never return `x - y`** for `int32_t`: `INT32_MAX - (-1)` overflows (UB), and even when it
  doesn't, the sign can come out wrong. The tests use extreme values.
- The comparators must be consistent (a total order), or `qsort`'s behaviour is undefined.

**Expected complexity:** O(1) per comparison. `find_task` is O(log n).

<details><summary>Hint 1</summary>

Cast the `const void *` arguments to the element type: `const int32_t *x = a;` (an implicit
conversion in C).
</details>
<details><summary>Hint 2</summary>

`return (x > y) - (x < y);` is overflow-free.
</details>
<details><summary>Hint 3</summary>

`bsearch` passes the *key* as the first argument. If you build a `task_info_t` key with only
`id` set, you can reuse `cmp_task_by_id`.
</details>
