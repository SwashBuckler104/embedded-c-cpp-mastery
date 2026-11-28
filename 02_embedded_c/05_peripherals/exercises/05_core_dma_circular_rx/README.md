# 05 · Core · Receive a UART stream with circular DMA

**Type:** implement · **Time:** 25-35 min

At high bit rates, one interrupt per byte is too much. The standard pattern: a DMA channel copies
every received byte into a RAM buffer in **circular** mode, forever, and software periodically
(on a timer, the UART idle-line interrupt, or the DMA half/full interrupts) picks up whatever is
new. The only hardware state you need is the DMA's `NDTR` register: the number of transfers left
before it wraps, counting down from the buffer size.

```
 buf: [ . . . X X X X . . . . . ]      write position = size - NDTR
              ^       ^
         last_pos    pos                new data: [last_pos, pos), possibly wrapping past the end
```

```c
typedef struct {
    const uint8_t *buf;   /* DMA target */
    uint16_t size;        /* its length; NDTR reloads to this value */
    uint16_t last_pos;    /* where the previous read stopped */
} dma_rx_t;

void   dma_rx_init(dma_rx_t *d, const uint8_t *buf, uint16_t size);
/* Copy the bytes received since the last call (at most cap of them) into out. ndtr is the value
 * just read from the DMA's NDTR register. Returns the number of bytes copied. */
size_t dma_rx_read(dma_rx_t *d, uint16_t ndtr, uint8_t *out, size_t cap);
```

## Rules
- `pos = size - ndtr`, and `ndtr == size` means position 0 (it has just wrapped or not started).
- If more than `cap` bytes are new, copy the oldest `cap` and leave the rest for the next call
  (`last_pos` advances by exactly what was copied).
- You can't detect the DMA lapping the reader (more than `size` bytes between calls). Note in a
  comment what a real system does about that.

**Expected complexity:** O(bytes copied).

<details><summary>Hint 1</summary>

Available bytes: `pos >= last_pos ? pos - last_pos : size - last_pos + pos`.
</details>
<details><summary>Hint 2</summary>

Copy in at most two `memcpy` chunks: from `last_pos` to the end of the buffer (or to `pos`), then
from 0.
</details>
<details><summary>Hint 3</summary>

Update `last_pos = (last_pos + copied) % size`.
</details>
