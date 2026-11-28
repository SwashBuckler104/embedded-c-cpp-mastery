# 01 · Warm-up · A message-ID generator

**Type:** implement · **Time:** 10 min

Each outgoing telemetry message needs a sequence ID. Implement a generator that returns
1, 2, 3, ... and wraps from `UINT32_MAX` back to **1** (0 is reserved to mean "no ID"). It also
needs a reset, for when the link reconnects.

```c
uint32_t next_id(void);
void reset_ids(void);      /* the next call to next_id() returns 1 */
```

## Constraints
- No global visible to other files: the state must have internal linkage.
- No heap.

<details><summary>Hint 1</summary>

A `static` local inside `next_id` would persist, but then `reset_ids` couldn't reach it. Where
must the state live so that both functions can see it, but nothing else can?
</details>
<details><summary>Hint 2</summary>

A file-scope `static uint32_t s_last_id;` has static storage and internal linkage.
</details>
<details><summary>Hint 3</summary>

Unsigned overflow is well defined (it wraps modulo 2^32), so `++s_last_id` going from
`UINT32_MAX` to 0 is legal. Then skip 0.
</details>
