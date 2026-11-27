// WORKSHEET — generated from ../src by tools/gen_worksheets.py.
// Replace every `// TODO:` with your own code, then run:
//   cmake -B build -DBUILD_WORKSHEETS=ON && cmake --build build -- -k && ctest --test-dir build -R worksheet
// Compare with the reference solution in src/ only after you've tried.

// 12_design_patterns / singleton / _1_peripheral_singleton
// Java: eager / lazy / double-checked locking / enum singleton.
//
// Hardware peripherals ARE singletons: there is exactly one UART2 on the chip.
// The C++ "Meyers singleton" (function-local static) is lazy AND thread-safe
// by the standard — the compiler inserts a guard. On firmware built with
// -fno-threadsafe-statics that guard is removed, so initialise singletons
// before starting the RTOS scheduler / enabling interrupts.
//
// Caveat: singletons are global state and make testing harder. Prefer passing
// references (dependency injection, see adapter/) and keep singletons for the
// truly-one-of hardware layer.

#include <cstdint>
#include <cstdio>

#include "emb/check.hpp"

class SystemClock {
public:
    static SystemClock& instance() {
        // TODO: function-local static (Meyers singleton)
    }

    SystemClock(const SystemClock&) = delete;
    SystemClock& operator=(const SystemClock&) = delete;

    void tick() { ++ms_; }
    uint32_t millis() const { return ms_; }
    static int constructions() { return constructions_; }

private:
    SystemClock() { ++constructions_; }   // private: nobody else can create one
    uint32_t ms_ = 0;
    static inline int constructions_ = 0;
};

// A template variant: one instance per peripheral index, still zero heap.
template <uint8_t Index>
class Uart {
public:
    static Uart& instance() {
        static Uart u;
        return u;
    }
    Uart(const Uart&) = delete;
    Uart& operator=(const Uart&) = delete;
    static constexpr uint8_t index() { return Index; }
    uint32_t bytes_sent = 0;

private:
    Uart() = default;
};

int main() {
    EMB_CHECK(SystemClock::constructions() == 0);   // lazy: not created yet

    SystemClock::instance().tick();
    SystemClock::instance().tick();
    auto& clk = SystemClock::instance();
    EMB_CHECK(clk.millis() == 2);
    EMB_CHECK(SystemClock::constructions() == 1);   // exactly one
    EMB_CHECK(&clk == &SystemClock::instance());
    // SystemClock copy = clk;   // <- won't compile

    Uart<1>::instance().bytes_sent += 10;
    Uart<2>::instance().bytes_sent += 3;
    EMB_CHECK(Uart<1>::instance().bytes_sent == 10);
    EMB_CHECK(Uart<2>::instance().bytes_sent == 3);
    EMB_CHECK(static_cast<void*>(&Uart<1>::instance()) != static_cast<void*>(&Uart<2>::instance()));

    std::printf("uptime %u ms\n", static_cast<unsigned>(clk.millis()));
    return emb::report("12_design_patterns/singleton/_1_peripheral_singleton");
}
