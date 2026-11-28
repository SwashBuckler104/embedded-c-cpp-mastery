# 05 · Core · Find the bug: freeing a linked list

**Type:** find the bug · **Time:** 15 min

Host-side tooling keeps parsed log events in a singly linked list. The free and remove
routines in [`exercise.c`](exercise.c) "work": without sanitizers every test passes. Under
`asan-ubsan`, ASan aborts with `heap-use-after-free`. Fix both functions.

```c
typedef struct node {
    struct node *next;
    int32_t value;
} node_t;

node_t *list_push_front(node_t *head, int32_t value); /* returns new head, or NULL on OOM */
void list_free(node_t *head);
/* Remove the first node holding `value`; returns true if one was removed. */
bool list_remove_first(node_t **head, int32_t value);
size_t list_length(const node_t *head);
```

```sh
ctest --preset asan-ubsan -L exercise -R list_free --output-on-failure
```

<details><summary>Hint 1</summary>

In `for (n = head; n != NULL; n = n->next) free(n);`, when does `n->next` get evaluated
relative to `free(n)`?
</details>
<details><summary>Hint 2</summary>

Save the successor before freeing: `node_t *next = n->next; free(n); n = next;`.
</details>
<details><summary>Hint 3</summary>

For removal, the pointer-to-pointer idiom avoids a special case for the head:
`for (node_t **pp = head; *pp; pp = &(*pp)->next)`. Unlink first, then free.
</details>

## What ASan prints
```
ERROR: AddressSanitizer: heap-use-after-free on address ... READ of size 8
    #0 list_free exercise.c:...
freed by thread T0 here:
    #0 free
    #1 list_free exercise.c:...
previously allocated by thread T0 here:
    #0 malloc
    #1 list_push_front exercise.c:...
```
The three stack traces (use, free, allocation) usually make the fix obvious.
