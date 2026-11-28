# 08 · Interview · Quiz: peripherals and buses

**Type:** quiz · **Time:** 10 min

True or false?

| # | Statement |
|---|---|
| 1 | With 8N1 framing, a UART at 115200 baud carries at most 11520 bytes per second. |
| 2 | SPI mode 0 is CPOL = 0, CPHA = 0: the clock idles low and data is sampled on the rising edge. |
| 3 | I2C lines are open-drain and need pull-up resistors. |
| 4 | SPI acknowledges every byte with an ACK bit, like I2C. |
| 5 | An I2C slave may hold SCL low to make the master wait (clock stretching). |
| 6 | Two UART devices must share a clock line to communicate. |
| 7 | A longer ADC sample time helps when measuring a high-impedance source. |
| 8 | A DMA channel in circular mode stops after filling the buffer once. |
| 9 | A floating (unconnected, no pull resistor) digital input reliably reads 0. |
| 10 | CAN uses a differential pair, which is why it tolerates electrical noise well. |
| 11 | Raising a motor's PWM frequency always improves efficiency. |
| 12 | The 7-bit I2C address 0x68 appears on the wire as the byte 0xD0 for a write. |

Write one line per statement in [`answer.txt`](answer.txt), formatted like `1 true`.

<details><summary>Hint 1</summary>

8N1 = 1 start bit, 8 data bits, no parity, 1 stop bit.
</details>
<details><summary>Hint 2</summary>

UART is *asynchronous*: both ends agree on a bit rate in advance, and the receiver resynchronises
on each start bit. SPI is synchronous but has no acknowledgement at all.
</details>
<details><summary>Hint 3</summary>

Each PWM switching event costs energy in the transistors, so switching losses grow with frequency.
The address byte is `addr << 1 | R/W`.
</details>
