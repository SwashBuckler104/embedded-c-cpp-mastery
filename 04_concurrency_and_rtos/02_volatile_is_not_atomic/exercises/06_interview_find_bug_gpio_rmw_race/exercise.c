/*
 * Exercise 06 - interview (15-20 min) - Find the bug: an LED that switches the motor off
 *
 * The main loop blinks a status LED on pin 5 of a GPIO port. A timer ISR drives a motor-enable
 * line on pin 9 of the same port. Every few hours the motor briefly stops for no visible
 * reason.
 *
 *     // main loop
 *     void led_set(bool on) {
 *         if (on) *GPIO_ODR |= (1u << LED_PIN);     // read-modify-write
 *         else    *GPIO_ODR &= ~(1u << LED_PIN);
 *     }
 *
 * If the ISR changes pin 9 between the main loop's read and write of ODR, the main loop writes
 * back the old pin-9 value. The port also has a bit set/reset register (BSRR, as on STM32):
 * writing a 1 to bit n (0-15) sets pin n, and writing a 1 to bit n + 16 clears it, in one
 * indivisible bus write that touches no other pins. Fix exercise.c using it.
 *
 *     extern volatile uint32_t *const GPIO_ODR;   // output data register (read/write)
 *     void gpio_bsrr_write(uint32_t value);       // atomic set/reset, provided by the "hardware"
 *     #define LED_PIN 5u
 *     #define MOTOR_PIN 9u
 *     void led_set(bool on);
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#define _POSIX_C_SOURCE 200809L

#include <pthread.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

extern volatile uint32_t *const GPIO_ODR;
void gpio_bsrr_write(uint32_t value);
#define LED_PIN 5u
#define MOTOR_PIN 9u

/* ===================== YOUR CODE ===================== */

void led_set(bool on) {
    if (on) {
        *GPIO_ODR |= (1u << LED_PIN);
    } else {
        *GPIO_ODR &= ~(1u << LED_PIN);
    }
}

/* ============ CHECKS (no need to edit below) ============ */

static int failures = 0;

static int check_eq(uintmax_t got, uintmax_t want, int line) {
    if (got != want) {
        printf("      line %d: got %jd, expected %jd\n", line, (intmax_t)got, (intmax_t)want);
        failures++;
        return 0;
    }
    return 1;
}

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

/* ---- simulated GPIO port ---- */
static uint32_t s_odr;                                 /* the register's storage */
static pthread_mutex_t s_bus = PTHREAD_MUTEX_INITIALIZER;
volatile uint32_t *const GPIO_ODR = &s_odr;

void gpio_bsrr_write(uint32_t value) { /* hardware applies set/reset atomically */
    pthread_mutex_lock(&s_bus);
    s_odr = (s_odr | (value & 0xFFFFu)) & ~(value >> 16);
    pthread_mutex_unlock(&s_bus);
}

/* ---- timer ISR: toggles the motor pin; runs atomically w.r.t. the main loop ---- */
enum { ISR_FIRES = 100000 };
static atomic_bool s_isr_done;

static void *timer_isr(void *arg) {
    (void)arg;
    for (int i = 0; i < ISR_FIRES; i++) {
        pthread_mutex_lock(&s_bus);
        s_odr ^= (1u << MOTOR_PIN); /* the ISR's own RMW cannot be interrupted by main */
        pthread_mutex_unlock(&s_bus);
    }
    atomic_store(&s_isr_done, true);
    return NULL;
}

static void test_led_blinking_never_disturbs_the_motor_pin(void) {
    s_odr = 0;
    pthread_t isr;
    pthread_create(&isr, NULL, timer_isr, NULL);
    bool on = false;
    while (!atomic_load(&s_isr_done)) {
        on = !on;
        led_set(on);
    }
    pthread_join(isr, NULL);
    /* ISR_FIRES is even: the motor pin must be back to 0 if no toggle was lost */
    check_eq((uintmax_t)((s_odr >> MOTOR_PIN) & 1u), 0u, __LINE__);
    check_eq((uintmax_t)((s_odr >> LED_PIN) & 1u), (uintmax_t)(on ? 1u : 0u), __LINE__);
}

int main(void) {
    run("led blinking never disturbs the motor pin",
        test_led_blinking_never_disturbs_the_motor_pin);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. A read-modify-write on a register shared with an ISR needs either a critical section or a
 *    hardware mechanism that makes the RMW unnecessary.
 *
 * 2. Set: gpio_bsrr_write(1u << LED_PIN). Clear: gpio_bsrr_write(1u << (LED_PIN + 16)).
 *
 * 3. No set/reset register on your MCU? Then disable interrupts around the RMW, or use
 *    Cortex-M3/M4 bit-banding, which maps every bit to its own word address so that a single write
 *    changes one bit.
 *
 * FOLLOW-UP QUESTIONS
 *   - Why isn't volatile on ODR enough? (It guarantees the read and the write happen, not that
 *     nothing happens between them.)
 *   - Which other peripheral registers are typically shared between contexts? (Interrupt enable
 *     registers, DMA control, timer compare registers.)
 */
