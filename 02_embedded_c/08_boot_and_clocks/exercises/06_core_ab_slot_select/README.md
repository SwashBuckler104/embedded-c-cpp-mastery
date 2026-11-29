# 06 · Core · Pick a firmware slot: A/B images with rollback

**Type:** implement · **Time:** 30-40 min

Over-the-air updates write the new firmware into the slot that isn't running, so a failed
download never breaks the unit. At every boot the bootloader picks a slot. Each slot starts with
a header, followed by the payload:

```c
typedef struct {
    uint32_t magic;   /* IMG_MAGIC */
    uint32_t version; /* higher is newer */
    uint32_t size;    /* payload bytes after the header, at least 1 */
    uint32_t crc32;   /* crc32_ieee() of the payload */
    uint32_t flags;   /* IMG_CONFIRMED: the application confirmed that it works */
} img_hdr_t;
```

A newly installed image is unconfirmed: it's on **trial**. The bootloader counts boot attempts
of each slot (`tries[slot]`, kept in a no-init RAM or a flash record, incremented by the caller
after each pick). The application sets `IMG_CONFIRMED` once it has run correctly. An unconfirmed
image that has already been tried `MAX_TRIES` times without confirming is treated as broken,
which rolls the unit back to the other slot.

```c
/* True if the slot holds a complete, intact image: the right magic, a size that fits in
 * slot_size after the header and is at least 1, and a matching CRC. */
bool image_valid(const uint8_t *slot, size_t slot_size);

/* Slot to boot (0 = A, 1 = B), or -1 if none. A slot is bootable if it's valid and either
 * confirmed or tried fewer than MAX_TRIES times. Of the bootable slots take the higher version;
 * on a tie, slot A. */
int select_slot(const uint8_t *const slots[2], size_t slot_size, const uint8_t tries[2]);
```

Read the header with `memcpy`, never by casting the byte pointer to `img_hdr_t *`: the buffer
may not be aligned, and the cast breaks the aliasing rules. `crc32_ieee` is provided in
[`api.h`](api.h); [09 Protocols and integrity](../../../09_protocols_and_integrity/lesson.md)
explains how it works.

```sh
ctest --preset debug -L exercise -R ab_slot_select --output-on-failure
```

<details><summary>Hint 1</summary>

Check `size` against `slot_size - sizeof(img_hdr_t)` before computing the CRC: a corrupted size
would otherwise send the CRC loop past the end of the slot.
</details>
<details><summary>Hint 2</summary>

Compute a "bootable" flag for each slot first, then compare versions only among bootable slots.
</details>
