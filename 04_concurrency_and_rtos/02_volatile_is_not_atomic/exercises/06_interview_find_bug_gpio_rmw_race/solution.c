#include "api.h"

void led_set(bool on) {
    /* One indivisible write that touches only the LED pin: nothing for an ISR
     * to interleave with, and no read of ODR at all. */
    gpio_bsrr_write(on ? (1u << LED_PIN) : (1u << (LED_PIN + 16u)));
}
