#include "api.h"

void led_set(bool on) {
    if (on) {
        *GPIO_ODR |= (1u << LED_PIN);
    } else {
        *GPIO_ODR &= ~(1u << LED_PIN);
    }
}
