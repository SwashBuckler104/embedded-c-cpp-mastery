#ifndef GPIO_RMW_API_H
#define GPIO_RMW_API_H
#include <stdbool.h>
#include <stdint.h>
extern volatile uint32_t *const GPIO_ODR;
void gpio_bsrr_write(uint32_t value);
#define LED_PIN 5u
#define MOTOR_PIN 9u
void led_set(bool on);
#endif
