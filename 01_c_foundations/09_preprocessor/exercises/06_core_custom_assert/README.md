# 06 · Core · A firmware assert macro

**Type:** implement · **Time:** 20-25 min

`<assert.h>` prints to `stderr` and calls `abort()`. Neither means anything on an MCU. Firmware
asserts instead record *where* they failed (file, line, expression text) in a crash log that
survives the reset, and then trigger the reset. Write the macro layer in
[`exercise/emb_assert.h`](exercise/emb_assert.h) and the runtime in
[`exercise/emb_assert.c`](exercise/emb_assert.c).

```c
typedef void (*assert_handler_t)(const char *file, int line, const char *expr);

void assert_set_handler(assert_handler_t h);       /* NULL restores the default */
void assert_fail(const char *file, int line, const char *expr);  /* calls the handler */

#define EMB_ASSERT(cond)              /* on failure: assert_fail(__FILE__, __LINE__, "cond") */
#define EMB_STATIC_ASSERT(cond, msg)  /* compile-time check, usable at file or block scope */
```

## Requirements
- `EMB_ASSERT(x > 0)` reports the expression text exactly as written: `"x > 0"`.
- `cond` is evaluated exactly once, whether it passes or fails.
- `EMB_ASSERT` is a single statement: it works as the body of an unbraced `if` followed by
  `else`, and needs a trailing `;`.
- The default handler (when none is set) records the failure in a static "crash record"
  (`assert_last_failure()`), standing in for a reset. Never call `abort` or `printf`.
- The handler pointer and crash record are file-private (`static`) in `emb_assert.c`.

**Expected complexity:** O(1).

<details><summary>Hint 1</summary>

`#cond` stringises the argument, and `__FILE__` and `__LINE__` expand where the macro is *used*,
which is what you want.
</details>
<details><summary>Hint 2</summary>

`#define EMB_ASSERT(cond) do { if (!(cond)) assert_fail(__FILE__, __LINE__, #cond); } while (0)`.
The parentheses around `cond` matter for `EMB_ASSERT(a || b)`.
</details>
<details><summary>Hint 3</summary>

`EMB_STATIC_ASSERT` can simply map to C11's `_Static_assert(cond, msg)`.
</details>
