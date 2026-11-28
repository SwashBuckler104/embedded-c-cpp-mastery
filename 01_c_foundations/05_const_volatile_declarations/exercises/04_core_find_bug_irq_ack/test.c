#include <string.h>

#include "api.h"
#include "emb_test.h"

/* Simulated peripheral. The register block is stored as plain words, and the
 * driver sees it through the irq_regs_t view (const ISR). After each call we
 * apply the write-1-to-clear semantics in "hardware". */
static union {
    uint32_t words[2];
    irq_regs_t regs;
} s_hw;

static void hw_set_pending(uint32_t flags) {
    s_hw.words[0] = flags;
    s_hw.words[1] = 0;
}
static uint32_t hw_after_ack(void) { return s_hw.words[0] & ~s_hw.words[1]; }

TEST(rx_only) {
    hw_set_pending(IRQ_RX);
    CHECK(handle_rx_irq(&s_hw.regs));
    CHECK_EQ(s_hw.words[1], IRQ_RX);
    CHECK_EQ(hw_after_ack(), 0);
}

TEST(rx_with_tx_and_error_pending) {
    hw_set_pending(IRQ_RX | IRQ_TX | IRQ_ERR);
    CHECK(handle_rx_irq(&s_hw.regs));
    CHECK_EQ(s_hw.words[1], IRQ_RX);
    CHECK_EQ(hw_after_ack(), IRQ_TX | IRQ_ERR); /* still pending for their handlers */
}

TEST(no_rx_pending) {
    hw_set_pending(IRQ_TX);
    CHECK(!handle_rx_irq(&s_hw.regs));
    CHECK_EQ(s_hw.words[1], 0); /* nothing written */
    CHECK_EQ(hw_after_ack(), IRQ_TX);
}
