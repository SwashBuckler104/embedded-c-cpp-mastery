# 02 · Warm-up · A stack allocator with markers

**Type:** implement · **Time:** 10-15 min

An arena with LIFO frees: take a **marker** (the current offset), allocate freely, then roll
back to the marker to free everything allocated since in one step. A recursive planner or a
nested processing stage uses it like a second call stack, but for big buffers.

```c
typedef struct { uint8_t *base; size_t cap; size_t top; size_t high_water; } stack_alloc_t;
typedef size_t stack_marker_t;

void   stack_init(stack_alloc_t *s, void *mem, size_t cap);
void  *stack_push(stack_alloc_t *s, size_t size, size_t align); /* NULL if full */
stack_marker_t stack_mark(const stack_alloc_t *s);
/* Roll back to an earlier marker. Ignores markers above the current top (stale). */
void   stack_release(stack_alloc_t *s, stack_marker_t m);
size_t stack_high_water(const stack_alloc_t *s);   /* peak `top` ever reached */
```

<details><summary>Hint 1</summary>

The push logic is the bump arena's. A marker is just the value of `top`.
</details>
<details><summary>Hint 2</summary>

Releasing to a marker greater than `top` would "allocate" memory without a push. Ignore it.
</details>
<details><summary>Hint 3</summary>

Record `high_water` on every successful push. It tells you how big the region really needs to
be, the same idea as stack painting.
</details>
