#include "api.h"
#include "emb_test.h"

/* --- simulated core and flash controller ------------------------------- */
static uint32_t g_primask; /* 1 = interrupts masked */
static int g_unmasked_steps;
static int g_steps;

void irq_disable(void) { g_primask = 1; }
void irq_enable(void) { g_primask = 0; }
uint32_t primask_get(void) { return g_primask; }
void primask_set(uint32_t primask) { g_primask = primask & 1u; }

void flash_hw_step(int step, uint32_t addr, uint32_t value) {
    (void)step;
    (void)addr;
    (void)value;
    g_steps++;
    if (!g_primask) {
        g_unmasked_steps++; /* an interrupt could have fired here */
    }
}

TEST(whole_flash_sequence_runs_masked) {
    g_primask = 0;
    g_unmasked_steps = g_steps = 0;
    flash_program_word(0x08010000u, 0xDEADBEEFu);
    CHECK_EQ(g_steps, 3);
    CHECK_EQ(g_unmasked_steps, 0);
    CHECK_EQ(g_primask, 0); /* interrupts back on afterwards */
}

TEST(logging_from_unmasked_code_restores_unmasked) {
    g_primask = 0;
    log_event(1);
    CHECK_EQ(g_primask, 0);
}

TEST(called_from_inside_a_caller_critical_section) {
    g_primask = 1; /* e.g. called from code that already masked interrupts */
    g_unmasked_steps = g_steps = 0;
    flash_program_word(0x08010004u, 1);
    CHECK_EQ(g_unmasked_steps, 0);
    CHECK_EQ(g_primask, 1); /* must NOT re-enable on the caller's behalf */
    log_event(2);
    CHECK_EQ(g_primask, 1);
}
