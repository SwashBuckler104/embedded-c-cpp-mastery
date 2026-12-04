/*
 * raii_guards.cpp - RAII guards: release a resource on every way out of a scope
 *
 * A resource is acquired in a constructor and released in the destructor,
 * so every way out of a scope (return, break, early error exit) releases it.
 * No exceptions needed: this is about control flow, not errors.
 *
 *   {                                     interrupts
 *       IrqMaskGuard g;    --acquire-->   masked     (save state, mask)
 *       if (bad) return;   --release-->   restored   (destructor runs)
 *       ...
 *   }                      --release-->   restored
 *
 * The guards here act on a simulated interrupt mask and peripheral clock, so
 * the program can print what they did.
 *
 * Build and run:
 *   g++ -std=c++20 -Wall -Wextra -g raii_guards.cpp -o raii_guards && ./raii_guards
 */
#include <cstdint>
#include <cstdio>

namespace hw {
// stands in for PRIMASK
bool irq_masked = false;
// stands in for an RCC enable bit with a use count
unsigned spi_clock_users = 0;
}  // namespace hw

// Nesting-safe: restores the previous state instead of unconditionally unmasking.
class IrqMaskGuard {
public:
    IrqMaskGuard() : was_masked_(hw::irq_masked) { hw::irq_masked = true; }
    ~IrqMaskGuard() { hw::irq_masked = was_masked_; }
    // copying a guard would release twice
    IrqMaskGuard(const IrqMaskGuard&) = delete;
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
    // clock on for the whole function
    SpiClock clock;
    {
        IrqMaskGuard guard;
        ++g_shared_counter;
        if (fail_early) {
            // both guards release here
            return -1;
        }
        // interrupts restored at this brace, clock still on
    }
    return hw::irq_masked ? -2 : 0;
}

static const char *masked(void) {
    return hw::irq_masked ? "masked" : "enabled";
}

int main() {
    std::printf("--- 1. Released on every path out of the function ---\n");
    const int ok = transfer(false);
    std::printf("transfer(false) = %d   -> interrupts %s, SPI clock users %u\n", ok, masked(),
                hw::spi_clock_users);
    const int early = transfer(true);
    std::printf("transfer(true)  = %d  -> interrupts %s, SPI clock users %u  (early "
                "return)\n",
                early, masked(), hw::spi_clock_users);
    std::printf("shared counter = %d  (both calls ran the critical section)\n",
                g_shared_counter);

    std::printf("\n--- 2. Nested guards restore the outer state ---\n");
    {
        IrqMaskGuard outer;
        {
            IrqMaskGuard inner;
            std::printf("inside inner:       interrupts %s\n", masked());
        }
        std::printf("after inner's end:  interrupts %s  (outer still holds them)\n", masked());
    }
    std::printf("after outer's end:  interrupts %s\n", masked());
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. Released on every path out of the function ---
 *   transfer(false) = 0   -> interrupts enabled, SPI clock users 0
 *   transfer(true)  = -1  -> interrupts enabled, SPI clock users 0  (early return)
 *   shared counter = 2  (both calls ran the critical section)
 *
 *   --- 2. Nested guards restore the outer state ---
 *   inside inner:       interrupts masked
 *   after inner's end:  interrupts masked  (outer still holds them)
 *   after outer's end:  interrupts enabled
 */
