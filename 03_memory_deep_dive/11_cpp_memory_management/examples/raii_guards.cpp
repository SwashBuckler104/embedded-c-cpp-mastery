/*
 * RAII: a resource is acquired in a constructor and released in the
 * destructor, so every way out of a scope (return, break, early error exit)
 * releases it. No exceptions needed: this is about control flow, not errors.
 *
 *   {                                  irq_mask_depth: 0
 *       IrqMaskGuard g;    ──acquire──►                1   (save state, mask)
 *       if (bad) return;   ──release──►                0   (destructor runs)
 *       ...
 *   }                      ──release──►                0
 *
 * The guards here act on a simulated interrupt mask and peripheral clock so
 * the test can observe them.
 */
#include <cstdint>

#include "emb_test.h"

namespace hw {
bool irq_masked = false;          // stands in for PRIMASK
unsigned spi_clock_users = 0;     // stands in for an RCC enable bit with a use count
}  // namespace hw

// Nesting-safe: restores the previous state instead of unconditionally unmasking.
class IrqMaskGuard {
public:
    IrqMaskGuard() : was_masked_(hw::irq_masked) { hw::irq_masked = true; }
    ~IrqMaskGuard() { hw::irq_masked = was_masked_; }
    IrqMaskGuard(const IrqMaskGuard&) = delete;  // copying a guard would release twice
    IrqMaskGuard& operator=(const IrqMaskGuard&) = delete;

private:
    bool was_masked_;
};

class SpiClock {
public:
    SpiClock() { ++hw::spi_clock_users; }
    ~SpiClock() { --hw::spi_clock_users; }
    SpiClock(const SpiClock&) = delete;
    SpiClock& operator=(const SpiClock&) = delete;
};

static int g_shared_counter = 0;

static int transfer(bool fail_early) {
    SpiClock clock;  // clock on for the whole function
    {
        IrqMaskGuard guard;
        ++g_shared_counter;
        if (fail_early) {
            return -1;  // both guards release here
        }
    }  // interrupts restored here, clock still on
    return hw::irq_masked ? -2 : 0;
}

TEST(released_on_every_path) {
    CHECK_EQ(transfer(false), 0);
    CHECK(!hw::irq_masked);
    CHECK_EQ(hw::spi_clock_users, 0u);
    CHECK_EQ(transfer(true), -1);
    CHECK(!hw::irq_masked);
    CHECK_EQ(hw::spi_clock_users, 0u);
    CHECK_EQ(g_shared_counter, 2);
}

TEST(nesting_restores_the_outer_state) {
    {
        IrqMaskGuard outer;
        {
            IrqMaskGuard inner;
            CHECK(hw::irq_masked);
        }
        CHECK(hw::irq_masked);  // still inside outer: must stay masked
    }
    CHECK(!hw::irq_masked);
}
