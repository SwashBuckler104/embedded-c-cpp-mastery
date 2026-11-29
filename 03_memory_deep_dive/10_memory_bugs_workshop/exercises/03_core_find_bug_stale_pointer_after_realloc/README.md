# 03 · Core · Find the bug: the log that loses its lines

**Type:** find the bug · **Time:** 15 min

A growable text buffer collects log lines for upload. Short logs are fine. Long ones lose text at
exactly the points where the buffer grew.

```c
typedef struct { char *data; size_t len, cap; } textbuf_t;

bool tb_init(textbuf_t *tb);                 /* 16 bytes to start, empty string */
bool tb_append(textbuf_t *tb, const char *s); /* grows by doubling; data stays NUL-terminated */
void tb_free(textbuf_t *tb);

/* provided by the platform (the test): like realloc and free */
void *buf_realloc(void *p, size_t n);
void buf_free(void *p);
```

The test's `buf_realloc` always moves the block, as a real allocator does whenever it can't grow
in place. Find the bug in [`exercise.c`](exercise.c). Under `asan-ubsan` you also get
AddressSanitizer's report, with the stacks of the bad access, the free and the allocation.

```sh
ctest --preset asan-ubsan -L exercise -R stale_pointer_after_realloc --output-on-failure
```

<details><summary>Hint 1</summary>

Which pointer is computed before the buffer might move, and used after?
</details>
<details><summary>Hint 2</summary>

Any pointer into a block is invalidated by `realloc`, whether or not the block moved this time.
Compute positions after growing, or keep offsets (`tb->len`) instead of pointers.
</details>
