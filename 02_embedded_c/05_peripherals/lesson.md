# Peripherals by example: timers and PWM, UART, ADC, DMA, I2C

## 1. Why it matters

Most firmware is glue between peripherals: a timer generates PWM for a motor, a UART streams
telemetry, an ADC samples a battery, DMA moves data without the CPU, and I2C talks to sensors.
Each peripheral has a small amount of arithmetic (dividers, scaling), a small state machine
(flags, transfers), and one or two classic traps (off-by-one registers, unacknowledged flags,
lost bytes). This topic works through them with the hardware simulated, so the logic is tested
before any board exists.

## 2. Mental model

```
           f_clk ──► [prescaler PSC+1] ──► counter 0..ARR ──► update event every (PSC+1)(ARR+1) clocks
 timer:                                       │
                                              └─ compare CCR: output high while CNT < CCR  (PWM)

 UART:   CPU/DMA ──► TX ring ──► DR ──► shift register ──► 8N1 frame: start | 8 data | stop
         CPU/DMA ◄── RX ring ◄── DR ◄── shift register ◄── (no clock wire: both ends agree on the baud)

 ADC:    pin ──► sample & hold (sample time) ──► 12-bit SAR conversion ──► DR (relative to VDDA)

 DMA:    peripheral DR ──► [channel: src, dst, count NDTR, circular?] ──► RAM buffer, no CPU per byte

 I2C:    master ──SCL/SDA (open-drain, pull-ups)──► S addr+R/W A data A ... P
```

Each peripheral is either **polled** (simple, wastes CPU), **interrupt-driven** (one interrupt per
event), or **DMA-driven** (one interrupt per block). Choose by data rate and latency budget.

## 3. Core concepts

### 3.1 Timers and PWM
`f = f_clk / ((PSC + 1) * (ARR + 1))`. Both registers hold "divide by N" as `N - 1`, and getting
that wrong costs exactly one count: the "1 kHz" PWM that measures 999 Hz (exercise 06). Pick the
smallest prescaler that lets `ARR` fit, which gives the most duty steps (exercise 01). With the
output active while `CNT < CCR`, the duty is `CCR / (ARR + 1)`, and 100 % needs `CCR = ARR + 1`
([examples/timer_and_baud_math.c](examples/timer_and_baud_math.c)). Real timers also have
*preload*: new `ARR`/`CCR` values take effect at the next update event, so a duty change never
produces a glitched period. Enable it.

### 3.2 UART: baud rate and buffering
The baud divider is fractional (`BRR = round(f_clk / baud)` with 16x oversampling), and the error
must stay well under the receiver's tolerance of about 2-3 % for both ends combined (exercise 02).
At 115200 baud a byte arrives every 87 µs, so receive by interrupt into a ring buffer, or by
circular DMA. For transmit, queue bytes in a ring and let the TXE interrupt feed `DR`, disabling
TXE when the ring empties, or it fires forever (exercise 03).

### 3.3 ADC: scaling you can trust
A reading is relative to `VDDA`. On a battery-powered board, measure the internal reference and
use its factory calibration value to compute the actual `VDDA` before converting counts to volts
([examples/adc_scaling.c](examples/adc_scaling.c)): a 2.8 V supply read as "3.3 V" over-reports
every voltage by 18 %. Summing `4^k` samples and shifting by `k` adds `k` bits of resolution if the
signal has a little noise (exercise 04). Longer sample times are needed for high-impedance sources
(resistor dividers on battery inputs).

### 3.4 DMA: circular receive
DMA in circular mode copies every received byte into a ring forever. Software only needs the
remaining-count register (`NDTR`) to know where the DMA is writing: `pos = size - NDTR`. It reads
what's new since the last position, handling the wrap (exercise 05), triggered by the UART
idle-line interrupt or the DMA half- and full-transfer interrupts. This is the standard way to
receive GNSS or telemetry streams at megabit rates with almost no CPU load.

### 3.5 I2C: the transaction is the protocol
Register reads use a write of the register address, a **repeated START**, then a read that ACKs
every byte except the last, which is NACKed, then STOP. Every NACK must still end with a STOP, or
the bus stays owned. Exercise 07's simulated slave checks each of these rules. Bus recovery (a
slave stuck holding SDA low after a reset) is done by clocking SCL up to 9 times, then sending a
STOP.

### 3.6 SPI and GPIO
Both are in [03 Memory-mapped I/O](../03_memory_mapped_io/lesson.md): a polled SPI transfer that
respects TXE/RXNE and reads every received byte, and a GPIO driver built on set/reset registers.

## 4. Pitfalls and UB

| Mistake | Consequence |
|---|---|
| `ARR = counts` instead of `counts - 1` | frequency off by one count (exercise 06) |
| duty from `ARR` instead of `ARR + 1` | 100 % duty still pulses low |
| changing `ARR`/`CCR` without preload | one glitched PWM period |
| baud divider truncated instead of rounded | larger error, framing errors at high rates |
| TXE interrupt left enabled with an empty buffer | ISR storm: TXE is always set when idle |
| ADC scaled with an assumed 3.3 V | every reading off when the supply sags |
| ADC sample time too short for a divider input | readings depend on the previous channel |
| DMA buffer read without handling the wrap | duplicated or dropped bytes (exercise 05) |
| DMA buffer in a cached region on M7 | stale data: clean/invalidate (see module 03) |
| I2C STOP between register write and read | some devices reset their pointer, others lose the bus |
| no STOP after a NACK | bus stays busy until reset |
| reading I2C without NACKing the last byte | the slave keeps driving SDA, so the STOP fails |

## 5. MISRA / CERT lens

- MISRA's rules about integer conversions (Rules 10.x) bite constantly in peripheral arithmetic:
  products of 16-bit values, `uint8_t` shifts and narrowing back to register widths. The
  conversion-clean style of [00 Compiler flags](../../00_toolchain_and_debugging/02_compiler_flags_and_warnings/lesson.md)
  applies directly.
- Defensive design guidelines in safety standards ask for timeouts on every hardware wait, range
  checks on configuration values, and plausibility checks on sensor data. Exercises 01 and 02
  reject impossible configurations instead of silently programming garbage.
- **CERT C:** guarantee that conversions don't lose data (INT31-C) and that unsigned arithmetic
  doesn't wrap unexpectedly (INT30-C), the bugs of divider and scaling code.

## 6. Interview questions

1. How do you configure a timer for a 20 kHz PWM from a 72 MHz clock with the most resolution?
   <details><summary>Answer</summary>

   Total division N = 72 MHz / 20 kHz = 3600, which fits in a 16-bit ARR with no prescaler:
   PSC = 0, ARR = 3599 (3600 counts per period, so 3600 duty steps). Duty = CCR / 3600. Enable
   preload so updates happen at period boundaries.
   </details>
2. How do you compute a UART's baud divider, and how much error is acceptable?
   <details><summary>Answer</summary>

   `USARTDIV = f_clk / (oversampling * baud)`, programmed in fixed point (`BRR = round(f_clk /
   baud)` with 16x oversampling). The combined error of both ends must stay below about 2-3 %
   (less with 8x oversampling), so check `|actual - target| / target` and choose clocks that divide
   nicely for high rates.
   </details>
3. How would you receive a continuous 1 Mbaud UART stream without losing bytes?
   <details><summary>Answer</summary>

   Circular DMA into a RAM ring, processed on the half-transfer, transfer-complete and UART
   idle-line interrupts. The read position comes from `size - NDTR`, wrap handled. Size the ring for
   the worst-case processing latency, and count overrun errors.
   </details>
4. Why measure VREFINT before converting ADC readings?
   <details><summary>Answer</summary>

   The ADC's full scale is VDDA, which varies with the supply (battery). The internal reference has
   a known voltage, and the factory stores its reading at VDDA = 3.0 V, so
   `VDDA = 3000 mV * CAL / raw`. Then volts = `VDDA * counts / 4095`.
   </details>
5. Describe an I2C register read at the bus level.
   <details><summary>Answer</summary>

   START, address with W, ACK, register address, ACK, repeated START, address with R, ACK, read
   bytes with the master ACKing each except the last (NACK), then STOP. On any NACK, issue a STOP
   and report the error.
   </details>
6. What are SPI modes?
   <details><summary>Answer</summary>

   CPOL sets the clock's idle level, and CPHA sets whether data is sampled on the first or second
   clock edge. Mode 0 (0,0): idle low, sample on rising. Mode 3 (1,1): idle high, sample on rising
   (the second edge). Master and slave must match, and devices document their mode.
   </details>
7. When would you use polling, interrupts or DMA for a peripheral?
   <details><summary>Answer</summary>

   Polling for rare, short, or start-up operations where latency doesn't matter. Interrupts for
   events at moderate rates that need a quick reaction (bytes at low baud, button edges). DMA for
   sustained streams or blocks (audio, high-baud UART, SPI displays, ADC scans), where per-byte
   interrupts would eat the CPU.
   </details>

## 7. Exercises

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | implement | [Choose prescaler and auto-reload for a timer frequency](exercises/01_warmup_timer_config/README.md) |
| 02 | warm-up | implement | [Compute a UART baud-rate register and its error](exercises/02_warmup_uart_baud/README.md) |
| 03 | core | implement | [Interrupt-driven UART transmit with a ring buffer](exercises/03_core_uart_tx_interrupt/README.md) |
| 04 | core | implement | [More ADC resolution by oversampling, and supply-independent volts](exercises/04_core_adc_oversampling/README.md) |
| 05 | core | implement | [Receive a UART stream with circular DMA](exercises/05_core_dma_circular_rx/README.md) |
| 06 | core | find the bug | [The 1 kHz PWM that isn't](exercises/06_core_find_bug_pwm_period/README.md) |
| 07 | interview | implement | [Read and write sensor registers over I2C](exercises/07_interview_i2c_register_access/README.md) |
| 08 | interview | quiz | [Peripherals and buses](exercises/08_interview_peripheral_quiz/README.md) |

```sh
cmake --preset asan-ubsan && cmake --build --preset asan-ubsan
ctest --preset asan-ubsan -L exercise -R _02_peripherals --output-on-failure
```

## 8. Further reading

- Elecia White, *Making Embedded Systems*, 2nd ed. (O'Reilly, 2024): the material on timers and
  PWM, communication peripherals, and DMA.
- STMicroelectronics, *RM0090 reference manual* (free): the general-purpose timer, USART (fractional
  baud rate generation), ADC (VREFINT) and DMA (circular mode, NDTR) chapters.
- NXP, *UM10204: I2C-bus specification and user manual* (free): START/repeated START/STOP, ACK and
  NACK, clock stretching and bus clear.
- STMicroelectronics, application note *AN2834: How to get the best ADC accuracy in STM32
  microcontrollers* (free): sample time, source impedance and oversampling.
- Jack Ganssle, *The Firmware Handbook* (Newnes, 2004): the chapters on timers, serial
  communications and analog I/O.
