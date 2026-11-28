# 04 · Core · Serialise an IMU packet to a fixed wire format

**Type:** implement · **Time:** 25-35 min

An IMU streams packets to a companion computer over UART. The wire format is fixed,
**big-endian**, with no padding:

| Offset | Size | Field | Encoding |
|---|---|---|---|
| 0 | 1 | `sync` | always `0xA5` |
| 1 | 2 | `seq` | uint16 |
| 3 | 4 | `timestamp_us` | uint32 |
| 7 | 6 | `gyro[3]` | 3 × int16 (two's complement), in units of 0.01 deg/s |
| 13 | 4 | `temp_c` | IEEE-754 binary32 float |
| 17 | 1 | `checksum` | XOR of bytes 0..16 |

Total: 18 bytes.

```c
typedef struct {
    uint16_t seq;
    uint32_t timestamp_us;
    int16_t gyro[3];
    float temp_c;
} imu_packet_t;

#define IMU_WIRE_SIZE 18u
/* Returns IMU_WIRE_SIZE, or 0 if out_size < IMU_WIRE_SIZE (nothing written). */
size_t imu_pack(const imu_packet_t *p, uint8_t *out, size_t out_size);
/* Returns true if sync and checksum are valid (then fills *p); false otherwise. */
bool imu_unpack(const uint8_t *in, size_t in_size, imu_packet_t *p);
```

## Constraints
- No `memcpy` of the struct and no packed structs: field by field.
- Signed and float fields go through their bit patterns. Use `memcpy` between `float` and
  `uint32_t`, never a pointer cast. Convert `int16_t` to `uint16_t` for the bits.
- Works for any alignment of `out`/`in`.

<details><summary>Hint 1</summary>

Write small `put_be16`/`put_be32`/`get_be16`/`get_be32` helpers first (exercise 03).
</details>
<details><summary>Hint 2</summary>

`(uint16_t)g` for a negative `int16_t g` is well defined (modular conversion to unsigned).
Going back, `(int16_t)u` for `u > 32767` is implementation-defined, so `memcpy` the bits, or
compute `(int32_t)u - 65536`.
</details>
<details><summary>Hint 3</summary>

`float` to bits: `uint32_t bits; memcpy(&bits, &p->temp_c, 4);`.
</details>

## Follow-ups
- Why is `sizeof(imu_packet_t)` not 17 or 18? Print it.
- How would you version this format so old receivers survive a new field?
- XOR checksum vs CRC-16: what errors does each catch?
