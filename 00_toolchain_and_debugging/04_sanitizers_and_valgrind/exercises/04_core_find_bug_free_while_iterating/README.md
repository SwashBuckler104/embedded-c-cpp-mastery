# 04 · Core · Find the bug: freeing list nodes while walking the list

**Type:** find the bug · **Time:** 15 min

A ground-station tool tracks the vehicles it has heard from in a singly linked list, with nodes
from a fixed-block pool (provided in [`exercise.c`](exercise.c), and sanitizer-aware: freed blocks
are filled with `0xDD` and poisoned under ASan). `prune_stale` removes every vehicle not heard
from since a given time:

```c
typedef struct vehicle { uint32_t id; uint32_t last_seen_ms; struct vehicle *next; } vehicle_t;

vehicle_t *track_add(vehicle_t **head, uint32_t id, uint32_t now_ms);  /* NULL if the pool is empty */
size_t     prune_stale(vehicle_t **head, uint32_t cutoff_ms);           /* returns how many were removed */
size_t     track_count(const vehicle_t *head);
```

With one stale vehicle it works. With two stale vehicles in a row, the debug build crashes and
ASan reports `use-after-poison` (the block was returned to the pool). Fix `prune_stale`.

<details><summary>Hint 1</summary>

Look at the loop's increment expression. When does it run, relative to `pool_free(n)`?
</details>
<details><summary>Hint 2</summary>

`for (n = *head; n; n = n->next)` reads `n->next` *after* the body freed `n`. The pool then filled
the block with `0xDD`.
</details>
<details><summary>Hint 3</summary>

Save `next` before freeing, or use the pointer-to-pointer walk from the linked-list exercise in
module 01: `for (vehicle_t **link = head; *link;) { if (stale) { victim = *link; *link =
victim->next; pool_free(victim); } else link = &(*link)->next; }`.
</details>
