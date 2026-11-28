# 06 · Interview · Find the bug: an LED that switches the motor off

**Type:** find the bug · **Time:** 15-20 min

The main loop blinks a status LED on pin 5 of a GPIO port. A timer ISR drives a motor-enable
line on pin 9 of the *same* port. Every few hours the motor briefly stops for no visible reason.

```c
/* main loop */
void led_set(bool on) {
    if (on) *GPIO_ODR |= (1u << LED_PIN);     /* read-modify-write */
    else    *GPIO_ODR &= ~(1u << LED_PIN);
}
```

If the ISR changes pin 9 between the main loop's read and write of `ODR`, the main loop writes
back the *old* pin-9 value. The port also has a **bit set/reset register** (`BSRR`, as on STM32):
writing a 1 to bit *n* (0-15) sets pin *n*, and writing a 1 to bit *n + 16* clears it, in one
indivisible bus write that touches no other pins. Fix [`exercise.c`](exercise.c) using it.

```c
extern volatile uint32_t *const GPIO_ODR;   /* output data register (read/write) */
void gpio_bsrr_write(uint32_t value);       /* atomic set/reset, provided by the "hardware" */
#define LED_PIN 5u
#define MOTOR_PIN 9u
void led_set(bool on);
```

<details><summary>Hint 1</summary>

A read-modify-write on a register shared with an ISR needs either a critical section or a
hardware mechanism that makes the RMW unnecessary.
</details>
<details><summary>Hint 2</summary>

Set: `gpio_bsrr_write(1u << LED_PIN)`. Clear: `gpio_bsrr_write(1u << (LED_PIN + 16))`.
</details>
<details><summary>Hint 3</summary>

No set/reset register on your MCU? Then disable interrupts around the RMW, or use Cortex-M3/M4
**bit-banding**, which maps every bit to its own word address so that a single write changes
one bit.
</details>

## Follow-ups
- Why isn't `volatile` on `ODR` enough? (It guarantees the read and the write happen, not that
  nothing happens between them.)
- Which other peripheral registers are typically shared between contexts? (Interrupt enable
  registers, DMA control, timer compare registers.)
