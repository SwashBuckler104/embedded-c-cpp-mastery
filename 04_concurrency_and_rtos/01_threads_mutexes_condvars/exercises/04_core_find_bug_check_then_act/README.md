# 04 · Core · Find the bug: check-then-act

**Type:** find the bug · **Time:** 15-20 min

A device registry lazily creates one handle per device ID the first time any thread asks for
it. Creating a handle is expensive (it opens the device, which the test simulates with a delay),
so the author kept the lookup outside the lock "for performance". Under load, the same device
is sometimes opened twice, and TSan reports a data race on the lookup.

```c
#define REG_MAX_DEVICES 16
typedef struct { uint32_t id; uint32_t open_count; } dev_handle_t;
/* Return the handle for id, creating it (exactly once per id) on first use. NULL if full. */
dev_handle_t *registry_get(uint32_t id);
uint32_t registry_creations(void);   /* total handles created */
void registry_reset(void);           /* test helper, single-threaded */
```

Fix [`exercise.c`](exercise.c). Run it with `--preset tsan`: the test fails on the race report
even when no duplicate happens to occur.

<details><summary>Hint 1</summary>

Between "not found" and "insert", another thread can do the same lookup and also find nothing.
That window is the bug.
</details>
<details><summary>Hint 2</summary>

The check and the act must be one atomic step: lock, look up, create if missing, unlock.
</details>
<details><summary>Hint 3</summary>

If creation must not happen under the lock (it's slow), double-checked locking needs atomics with
acquire/release, and is easy to get wrong. A "creating" state in the slot plus a condition
variable is another option. For this exercise, holding the lock is correct and fine.
</details>

## Follow-ups
- Name other check-then-act races: `if (access(path)) open(path)` (TOCTOU), lazy singletons,
  "if (!queue_full) push".
- Why is "it only happens under load" a hallmark of race conditions?
