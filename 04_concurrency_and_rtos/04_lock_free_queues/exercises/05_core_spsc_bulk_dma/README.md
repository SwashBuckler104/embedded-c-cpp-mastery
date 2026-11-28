# 05 · Core · Zero-copy bulk access for DMA

**Type:** implement · **Time:** 30-40 min

A UART or SPI DMA engine wants a **contiguous** region of memory to write into, not
byte-by-byte pushes. Extend the SPSC byte ring with a two-phase API: the producer asks for the
largest contiguous free region, lets "DMA" fill some of it, then commits. The consumer does the
same for reading. No data is copied in between.

```
 buf:  [ r r r . . . . . . . r r ]     r = readable, . = free
            tail^       head^           write region: from head to the END of the array
                                        (free space wraps, but a DMA transfer can't)
```

```c
#define BYTERING_CAP 256u
typedef struct { uint8_t buf[BYTERING_CAP]; _Alignas(64) atomic_uint head; _Alignas(64) atomic_uint tail; } bytering_t;

void   br_init(bytering_t *r);
/* Producer: *p gets the start of the largest CONTIGUOUS free region; returns its length. */
size_t br_write_region(bytering_t *r, uint8_t **p);
void   br_write_commit(bytering_t *r, size_t n);         /* n <= the last region length */
/* Consumer: the largest contiguous readable region. */
size_t br_read_region(bytering_t *r, const uint8_t **p);
void   br_read_commit(bytering_t *r, size_t n);
```

## Constraints
- A contiguous region never crosses the end of the array. When the free or readable space wraps,
  report only the part up to the end. The next call returns the rest from the start.
- Memory orders exactly as in the SPSC queue: commit with release, and read the other side's
  index with acquire.
- TSan-clean with a producer and a consumer moving random-sized chunks.

<details><summary>Hint 1</summary>

Free space is `CAP - (head - tail)`. The contiguous part is `min(free, CAP - (head & (CAP-1)))`.
</details>
<details><summary>Hint 2</summary>

Readable is `head - tail`. The contiguous part is `min(readable, CAP - (tail & (CAP-1)))`.
</details>
<details><summary>Hint 3</summary>

Commit is just `index += n` with release. Make sure the DMA writes into the region complete
before the commit. On real hardware that means waiting for the transfer-complete flag, plus a
cache invalidate on an M7.
</details>

## Follow-ups
- How does a UART receive DMA in circular mode map onto this? (The DMA counter register gives
  `head`, and the idle-line interrupt tells you when to read it.)
- Why do many drivers use *two* fixed buffers (ping-pong) instead?
