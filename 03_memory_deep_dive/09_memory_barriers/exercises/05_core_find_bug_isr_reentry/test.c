#include <stdbool.h>
#include <stdint.h>

#include "api.h"
#include "emb_test.h"

/* ---- model: a one-entry write buffer in front of the timer ---- */
static uint32_t g_sr;          /* the timer's status register, as the timer sees it */
static bool g_pending_write;
static uint32_t g_pending_addr, g_pending_value;

static void drain(void) {
    if (g_pending_write) {
        if (g_pending_addr == TIM2_SR) {
            g_sr &= g_pending_value; /* rc_w0: written zeros clear bits */
        }
        g_pending_write = false;
    }
}

uint32_t reg_read(uint32_t addr) {
    drain(); /* a read from the peripheral bus waits for earlier writes */
    return addr == TIM2_SR ? g_sr : 0u;
}

void reg_write(uint32_t addr, uint32_t value) {
    drain(); /* the buffer holds one write: the next one pushes it out */
    g_pending_write = true;
    g_pending_addr = addr;
    g_pending_value = value;
}

void cpu_dsb(void) { drain(); }

/* The NVIC: on exception return, if the line is still high, the handler runs again. */
static unsigned run_interrupt(void) {
    unsigned entries = 0;
    g_sr |= TIM_SR_UIF; /* the timer overflows */
    while ((g_sr & TIM_SR_UIF) != 0u && entries < 10u) {
        TIM2_IRQHandler();
        entries++;
    }
    drain(); /* later bus activity eventually completes the write */
    return entries;
}

TEST(one_entry_per_overflow) {
    const uint32_t before = ticks();
    unsigned total_entries = 0;
    for (int ms = 0; ms < 100; ms++) {
        total_entries += run_interrupt();
    }
    CHECK_EQ(total_entries, 100u);
    CHECK_EQ(ticks() - before, 100u);
}
