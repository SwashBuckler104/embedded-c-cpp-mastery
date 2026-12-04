/*
 * Solution 06 - Find the bug: an LED that switches the motor off
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <threads.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

extern volatile uint32_t *const GPIO_ODR;
void gpio_bsrr_write(uint32_t value);
#define LED_PIN 5u
#define MOTOR_PIN 9u

/* ===================== SOLUTION ===================== */

void led_set(bool on) {
    /* One indivisible write that touches only the LED pin: nothing for an ISR
     * to interleave with, and no read of ODR at all. */
    gpio_bsrr_write(on ? (1u << LED_PIN) : (1u << (LED_PIN + 16u)));
}

/* ============ CHECKS (same as exercise.c) ============ */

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
static mtx_t s_bus; /* set up by mtx_init at the start of main() */
volatile uint32_t *const GPIO_ODR = &s_odr;

void gpio_bsrr_write(uint32_t value) { /* hardware applies set/reset atomically */
    mtx_lock(&s_bus);
    s_odr = (s_odr | (value & 0xFFFFu)) & ~(value >> 16);
    mtx_unlock(&s_bus);
}

/* ---- timer ISR: toggles the motor pin; runs atomically w.r.t. the main loop ---- */
enum { ISR_FIRES = 100000 };
static atomic_bool s_isr_done;

static int timer_isr(void *arg) {
    (void)arg;
    for (int i = 0; i < ISR_FIRES; i++) {
        mtx_lock(&s_bus);
        s_odr ^= (1u << MOTOR_PIN); /* the ISR's own RMW cannot be interrupted by main */
        mtx_unlock(&s_bus);
    }
    atomic_store(&s_isr_done, true);
    return 0;
}

static void test_led_blinking_never_disturbs_the_motor_pin(void) {
    s_odr = 0;
    thrd_t isr;
    thrd_create(&isr, timer_isr, NULL);
    bool on = false;
    while (!atomic_load(&s_isr_done)) {
        on = !on;
        led_set(on);
    }
    thrd_join(isr, NULL);
    /* ISR_FIRES is even: the motor pin must be back to 0 if no toggle was lost */
    check_eq((uintmax_t)((s_odr >> MOTOR_PIN) & 1u), 0u, __LINE__);
    check_eq((uintmax_t)((s_odr >> LED_PIN) & 1u), (uintmax_t)(on ? 1u : 0u), __LINE__);
}

int main(void) {
    mtx_init(&s_bus, mtx_plain);
    run("led blinking never disturbs the motor pin",
        test_led_blinking_never_disturbs_the_motor_pin);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
