// WORKSHEET — generated from ../src by tools/gen_worksheets.py.
// Replace every `// TODO:` with your own code, then run:
//   cmake -B build -DBUILD_WORKSHEETS=ON && cmake --build build -- -k && ctest --test-dir build -R worksheet
// Compare with the reference solution in src/ only after you've tried.

// 02_oop / _4_raii_and_rule_of_five
// Java relies on GC + try-with-resources. C++ has RAII: the destructor runs
// *deterministically* when an object leaves scope. In firmware RAII is used for:
//   - interrupt-disable sections (re-enable on every return path)
//   - chip-select lines on SPI
//   - mutex locks in an RTOS
//
// Rule of five: if you write one of {destructor, copy ctor, copy assign,
// move ctor, move assign}, think about all five. For hardware handles you
// usually DELETE copying — two objects must not own the same peripheral.

#include <cstdint>
#include <cstdio>

#include "emb/check.hpp"

namespace sim {
bool irq_enabled = true;
bool spi_cs_low = false;
}  // namespace sim

// Disables interrupts for the lifetime of the object.
class InterruptLock {
public:
    InterruptLock() : was_enabled_(sim::irq_enabled) { sim::irq_enabled = false; }   // __disable_irq()
    ~InterruptLock() { sim::irq_enabled = was_enabled_; }                            // restore state

    InterruptLock(const InterruptLock&) = delete;
    InterruptLock& operator=(const InterruptLock&) = delete;
    InterruptLock(InterruptLock&&) = delete;
    InterruptLock& operator=(InterruptLock&&) = delete;

private:
    bool was_enabled_;
};

// Asserts SPI chip-select while alive.
class ChipSelect {
public:
    ChipSelect() {
        // TODO: pull CS low
    }
    ~ChipSelect() {
        // TODO: release CS (high)
    }
    ChipSelect(const ChipSelect&) = delete;
    ChipSelect& operator=(const ChipSelect&) = delete;
    ChipSelect(ChipSelect&&) = delete;
    ChipSelect& operator=(ChipSelect&&) = delete;
};

uint32_t g_shared_counter = 0;

// Early returns are safe: the lock is released on every path.
bool increment_if_below(uint32_t limit) {
    InterruptLock lock;
    EMB_CHECK(!sim::irq_enabled);
    if (g_shared_counter >= limit) {
        return false;            // destructor re-enables IRQs here...
    }
    ++g_shared_counter;
    return true;                 // ...and here
}

int main() {
    EMB_CHECK(increment_if_below(1));
    EMB_CHECK(sim::irq_enabled);
    EMB_CHECK(!increment_if_below(1));
    EMB_CHECK(sim::irq_enabled);

    // Nested locks restore the *previous* state, not blindly "enabled".
    {
        InterruptLock outer;
        {
            InterruptLock inner;
        }
        EMB_CHECK(!sim::irq_enabled);  // still disabled — outer lock alive
    }
    EMB_CHECK(sim::irq_enabled);

    {
        ChipSelect cs;
        EMB_CHECK(sim::spi_cs_low);
        std::printf("SPI transfer while CS is low...\n");
    }
    EMB_CHECK(!sim::spi_cs_low);

    return emb::report("02_oop/_4_raii_and_rule_of_five");
}
