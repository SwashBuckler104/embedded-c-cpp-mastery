# 06 · Core · Find the bug: the Modbus master that only talks to itself

**Type:** find the bug · **Time:** 15 min

A Modbus RTU master reads holding registers from a sensor on an RS-485 bus. The unit tests,
which build a request and check it with the same code, all pass. On the bus, every sensor ignores
every request, and every reply is rejected as corrupt.

A Modbus RTU frame is `slave address | function | data | CRC`. The 16-bit fields in the data
(register address, count) are big-endian. The CRC is CRC-16/MODBUS (reflected polynomial 0xA001,
initial value 0xFFFF), computed over everything before it.

```c
uint16_t modbus_crc16(const uint8_t *p, size_t n);

/* Function 0x03 request: slave, 0x03, first register (2 bytes), count (2 bytes), CRC (2 bytes).
 * Returns 8. */
size_t modbus_read_holding(uint8_t slave, uint16_t first_reg, uint16_t count, uint8_t out[8]);

/* True if the frame is at least 4 bytes and its last two bytes are the right CRC. */
bool modbus_frame_ok(const uint8_t *frame, size_t n);
```

The test now includes frames captured from real devices. Find the bug in
[`exercise.c`](exercise.c).

```sh
ctest --preset debug -L exercise -R find_bug_modbus_crc --output-on-failure
```

<details><summary>Hint 1</summary>

A request for 3 registers from 0x006B on slave 0x11 is, on the wire, `11 03 00 6B 00 03 76 87`.
What CRC value does `modbus_crc16` return for the first six bytes?
</details>
<details><summary>Hint 2</summary>

Modbus sends its data fields big-endian, but the CRC low byte first. Code that writes and checks
the CRC with the same wrong order passes every loopback test.
</details>
