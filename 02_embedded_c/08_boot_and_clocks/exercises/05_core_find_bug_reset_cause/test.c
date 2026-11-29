#include <stdint.h>

#include "api.h"
#include "emb_test.h"

#define ALL_FLAGS (CSR_LPWR | CSR_WWDG | CSR_IWDG | CSR_SFT | CSR_POR | CSR_PIN | CSR_BOR)

static uint32_t g_csr;
uint32_t csr_read(void) { return g_csr; }
void csr_write(uint32_t value) {
    if (value & CSR_RMVF) {
        g_csr &= ~ALL_FLAGS;
    }
}

/* What the hardware sets for each kind of reset: flags accumulate (sticky). */
static void hw_reset(uint32_t flags) { g_csr |= flags; }

TEST(each_cause_on_a_clean_register) {
    const struct {
        uint32_t flags;
        reset_cause_t want;
    } cases[] = {
        {CSR_POR | CSR_BOR | CSR_PIN, RST_POWER_ON},
        {CSR_BOR | CSR_PIN, RST_BROWNOUT},
        {CSR_PIN, RST_PIN},
        {CSR_SFT | CSR_PIN, RST_SOFTWARE},
        {CSR_IWDG | CSR_PIN, RST_IWDG},
        {CSR_WWDG | CSR_PIN, RST_WWDG},
        {CSR_LPWR | CSR_PIN, RST_LOW_POWER},
        {0, RST_UNKNOWN},
    };
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        g_csr = 0;
        hw_reset(cases[i].flags);
        CHECK_EQ(reset_cause_get(), cases[i].want);
    }
}

TEST(a_field_unit_over_several_boots) {
    g_csr = 0;
    hw_reset(CSR_POR | CSR_BOR | CSR_PIN);
    CHECK_EQ(reset_cause_get(), RST_POWER_ON);
    hw_reset(CSR_IWDG | CSR_PIN); /* firmware hung */
    CHECK_EQ(reset_cause_get(), RST_IWDG);
    hw_reset(CSR_PIN); /* someone pressed the button */
    CHECK_EQ(reset_cause_get(), RST_PIN);
    hw_reset(CSR_SFT | CSR_PIN); /* firmware update */
    CHECK_EQ(reset_cause_get(), RST_SOFTWARE);
    hw_reset(CSR_BOR | CSR_PIN); /* supply sagged */
    CHECK_EQ(reset_cause_get(), RST_BROWNOUT);
    CHECK_EQ(g_csr, 0u); /* cleared after every read */
}
