# 03 · Core · `container_of`: from an embedded node back to its owner

**Type:** implement · **Time:** 20 min

Intrusive lists put the link *inside* the object, so adding an object to a list allocates
nothing. The Linux kernel, FreeRTOS (`ListItem_t` inside the TCB) and Zephyr all do this.
Given a pointer to the embedded node, `offsetof` lets you recover the containing object.

```
 task_t at 0x1000:  [ id (4) | priority (1) | pad (3) | node (8) | name[8] ]
                                                       ^ 0x1008 = node pointer
 container_of(node) = (char *)node - offsetof(task_t, node) = 0x1000
```

```c
typedef struct list_node { struct list_node *next; } list_node_t;
typedef struct { uint32_t id; uint8_t priority; list_node_t node; char name[8]; } task_t;

task_t *task_from_node(list_node_t *n);                        /* NULL -> NULL */
/* Walk the list starting at head; count tasks with priority >= min_prio. */
size_t count_at_least(list_node_t *head, uint8_t min_prio);
/* Return the task with the highest priority (first one wins ties); NULL for an empty list. */
task_t *highest_priority(list_node_t *head);
```

## Constraints
- Use `offsetof`. No assumption about where `node` sits in the struct (the test would still pass
  if a member were added before it).
- No heap.

<details><summary>Hint 1</summary>

Do the arithmetic on a `char *` (byte granularity), then convert to `task_t *`.
</details>
<details><summary>Hint 2</summary>

`(task_t *)(void *)((char *)n - offsetof(task_t, node))`. The `void *` step avoids
`-Wcast-align` complaints on strict targets.
</details>
<details><summary>Hint 3</summary>

The standard-blessed form of the Linux macro:
`#define CONTAINER_OF(ptr, type, member) ((type *)(void *)((char *)(ptr) - offsetof(type, member)))`.
</details>

## Follow-ups
- Why is this well-defined? (The node is a sub-object of the task, and character-pointer
  arithmetic within one object is allowed.)
- How do intrusive lists let one object sit in two lists at once? (Two node members.)
