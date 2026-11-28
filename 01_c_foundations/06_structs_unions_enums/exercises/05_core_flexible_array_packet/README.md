# 05 · Core · Variable-length packets with a flexible array member

**Type:** implement · **Time:** 25 min

A ground-station tool (host side, where the heap is fine) queues telemetry packets of varying
size. A *flexible array member* puts the payload directly after the header in **one**
allocation: one `malloc`, one `free`, and the header and data are adjacent in memory (good for
caches, and the packet can be handed to I/O as one block).

```c
typedef struct {
    uint16_t id;
    uint16_t len;      /* payload bytes */
    uint32_t crc;      /* simple checksum, see below */
    uint8_t  data[];   /* flexible array member */
} packet_t;

packet_t *packet_create(uint16_t id, const uint8_t *payload, size_t len); /* NULL on failure */
packet_t *packet_append(packet_t *p, const uint8_t *more, size_t n);      /* realloc-style */
uint32_t  packet_checksum(const uint8_t *data, size_t len);               /* sum of bytes, then ~ */
void      packet_destroy(packet_t *p);
```

## Constraints
- Allocate `offsetof(packet_t, data) + len` bytes (or `sizeof(packet_t) + len`; both are fine,
  and the README follow-up asks why they can differ).
- `len` must fit in `uint16_t`: reject larger payloads (and appends that would exceed 65535)
  by returning NULL. A failed `packet_append` leaves the original packet valid and unchanged.
- `crc` always matches the current payload. `packet_checksum` of an empty payload is
  `0xFFFFFFFF`.
- `payload` may be NULL only when `len == 0`.

**Expected complexity:** O(len).

## Follow-up
Why can `sizeof(packet_t)` be larger than `offsetof(packet_t, data)`? (Think about a struct
whose last fixed member is a `uint8_t` but which also contains a `uint32_t`.)

<details><summary>Hint 1</summary>

`packet_t *p = malloc(offsetof(packet_t, data) + len);`, then fill in the header and
`memcpy(p->data, payload, len)` (skip the `memcpy` when `len == 0`, because `payload` may be
NULL).
</details>
<details><summary>Hint 2</summary>

For `packet_append`, check `p->len + n <= UINT16_MAX` before calling `realloc`. Assign the
result of `realloc` to a temporary, so the original packet isn't lost if it fails.
</details>
<details><summary>Hint 3</summary>

After `realloc` succeeds, the old pointer is invalid. Copy the new bytes to `q->data + q->len`,
then update `len` and `crc`.
</details>
