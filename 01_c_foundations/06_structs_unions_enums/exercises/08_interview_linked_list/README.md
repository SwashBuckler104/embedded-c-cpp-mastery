# 08 · Interview · Linked list operations with a pointer to a pointer

**Type:** implement · **Time:** 25-35 min

Singly linked lists are still a staple of interviews, and of RTOS kernels and drivers (ready
lists, timer lists, free lists). The interviewer usually wants to see the
**pointer-to-pointer** technique, which removes the special case for the head node.

```c
typedef struct node { int32_t key; struct node *next; } node_t;

void    list_insert_sorted(node_t **head, node_t *n);   /* ascending; equal keys: after existing ones */
node_t *list_remove_key(node_t **head, int32_t key);    /* unlink and return the first match, or NULL */
void    list_reverse(node_t **head);                    /* in place */
node_t *list_middle(node_t *head);                      /* second middle for even lengths; NULL if empty */
```

Nodes are owned by the caller (statically allocated in the tests): the list never allocates
or frees.

## Constraints
- O(1) extra memory for every operation.
- `list_insert_sorted` and `list_remove_key` must not have a separate `if (node == *head)`
  branch: walk a `node_t **` that points at the link you might change.
- `list_middle` in a single pass (fast and slow pointers).

**Expected complexity:** O(n) each.

## Follow-ups
- How do you detect a cycle? (Floyd's algorithm: the same fast/slow idea.)
- Why do RTOS kernels prefer doubly linked, intrusive lists?
- How would you make insertion safe against an ISR that also walks the list?

<details><summary>Hint 1</summary>

`node_t **link = head; while (*link && (*link)->key <= n->key) link = &(*link)->next;`. Then
`n->next = *link; *link = n;` covers the empty list, the head and the middle alike.
</details>
<details><summary>Hint 2</summary>

Reverse with three pointers: `prev = NULL`, `cur = *head`. Repeatedly save `next = cur->next`,
point `cur->next = prev`, and advance. At the end `*head = prev`.
</details>
<details><summary>Hint 3</summary>

Middle: `slow` moves one node per step and `fast` two. When `fast` or `fast->next` is NULL,
`slow` is the middle (the second of two middles for an even length).
</details>
