# 07 · Interview · A lock-free stack, and the ABA problem

**Type:** implement · **Time:** 40-60 min

A Treiber stack is the classic lock-free structure: push and pop are a compare-and-swap on the
`head`. Here it manages **indices into a fixed node pool** (no heap), which is also how
lock-free free lists in RTOS kernels and DSP runtimes are built.

The naive version has the **ABA problem**:

```
 head -> A -> B -> C
 T1: pop reads head = A, next = B, then is preempted
 T2: pops A, pops B, pushes A back            head -> A -> C   (B is in use elsewhere!)
 T1: CAS(head, A, B) SUCCEEDS (head is A again) head -> B  ... but B is not free: corruption
```

The fix is a **tag** (version counter) stored next to the index in the same atomic word. Every
successful push or pop increments it, so T1's CAS fails because the tag moved on.

```c
#define LFS_CAP 256u
#define LFS_NIL 0xFFFFFFFFu
typedef struct {
    _Atomic uint64_t head;          /* low 32 bits: top index (LFS_NIL = empty), high 32: tag */
    _Atomic uint32_t next[LFS_CAP]; /* next[i]: the node below i */
} lfstack_t;

void     lfs_init(lfstack_t *s);                    /* empty stack, tag 0 */
void     lfs_push(lfstack_t *s, uint32_t idx);
bool     lfs_pop(lfstack_t *s, uint32_t *idx);       /* false if empty */
uint32_t lfs_tag(const lfstack_t *s);                /* tag of the current head */
```

## Constraints
- Lock-free: CAS loops only. `next[]` entries are atomics (a pop reads `next[top]` while another
  thread may be re-pushing that node, so plain reads would be a data race).
- Every successful push and pop increments the tag by exactly 1. The test checks this.
- Push publishes with **release** (the node's data written before the push is visible to the
  popper), and pop uses **acquire**.

<details><summary>Hint 1</summary>

Pack and unpack: `make(idx, tag) = ((uint64_t)tag << 32) | idx`, `idx = (uint32_t)w`,
`tag = (uint32_t)(w >> 32)`.
</details>
<details><summary>Hint 2</summary>

Push: `old = load(head)`, then `next[idx] = index(old)` (relaxed), then
`CAS(head, &old, make(idx, tag(old) + 1))` with release on success, and retry on failure.
</details>
<details><summary>Hint 3</summary>

Pop: `old = load(head, acquire)`. If empty, return false. `nxt = next[index(old)]` (relaxed),
then `CAS(head, &old, make(nxt, tag(old) + 1))` (acq_rel). If `nxt` was read from a node that
changed meanwhile, the tag guarantees the CAS fails.
</details>

## Follow-ups
- Why does a 32-bit tag only make ABA *astronomically unlikely* rather than impossible?
- On Cortex-M3+, LDREX/STREX (load-linked/store-conditional) avoids ABA by construction for a
  single word. Why? (Any write to the monitored address breaks the reservation.)
- Hazard pointers and epoch-based reclamation solve the related memory-reclamation problem for
  heap nodes. What's that problem?
