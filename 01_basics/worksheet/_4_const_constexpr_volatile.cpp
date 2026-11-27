// WORKSHEET — generated from ../src by tools/gen_worksheets.py.
// Replace every `// TODO:` with your own code, then run:
//   cmake -B build -DBUILD_WORKSHEETS=ON && cmake --build build -- -k && ctest --test-dir build -R worksheet
// Compare with the reference solution in src/ only after you've tried.

// 01_basics / _4_const_constexpr_volatile
// Java has `final`. C++ splits that idea into several keywords that matter a
// lot in firmware:
//   const      - "I won't modify it" (may still be computed at runtime)
//   constexpr  - "can be computed at compile time" -> lives in flash, costs no RAM
//   consteval  - "MUST be computed at compile time"
//   volatile   - "hardware may change this behind your back, always really read/write it"

#include <array>
#include <cstdint>
#include <cstdio>

#include "emb/check.hpp"

constexpr uint32_t kSystemClockHz = 16'000'000;

// Compute a UART baud-rate divider at compile time.
consteval uint32_t uart_divider(uint32_t clock_hz, uint32_t baud) {
    // TODO: rounded integer division clock/(16*baud)
}

// Build a lookup table at compile time: squares of 0..N-1.
// On an MCU a `constexpr` table like this is placed in flash (.rodata), not RAM.
template <std::size_t N>
constexpr std::array<uint16_t, N> make_square_table() {
    std::array<uint16_t, N> table{};
    // TODO: fill table[i] = i*i
    return table;
}

constexpr auto kSquares = make_square_table<16>();
static_assert(kSquares[12] == 144);

// `volatile` demo: without it, the optimiser may turn this loop into
// "read once, spin forever" because nothing in *this* code changes the flag.
volatile bool g_data_ready = false;  // set by an interrupt in real firmware

void fake_interrupt() { g_data_ready = true; }

int wait_for_data(int max_polls) {
    int polls = 0;
    while (!g_data_ready && polls < max_polls) {
        ++polls;
        if (polls == 3) {
            fake_interrupt();  // pretend the hardware fired
        }
    }
    return polls;
}

int main() {
    constexpr uint32_t div = uart_divider(kSystemClockHz, 115200);
    std::printf("UART divider for 115200 baud @16MHz = %u\n", static_cast<unsigned>(div));
    EMB_CHECK(div == 9);

    EMB_CHECK(kSquares[0] == 0);
    EMB_CHECK(kSquares[15] == 225);

    // const pointer vs pointer to const — read right-to-left.
    uint32_t value = 5;
    const uint32_t* p_to_const = &value;   // can't change *p_to_const
    uint32_t* const const_p = &value;      // can't re-point const_p
    *const_p = 6;
    EMB_CHECK(*p_to_const == 6);

    EMB_CHECK(wait_for_data(100) == 3);

    return emb::report("01_basics/_4_const_constexpr_volatile");
}
