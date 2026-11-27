// WORKSHEET — generated from ../src by tools/gen_worksheets.py.
// Replace every `// TODO:` with your own code, then run:
//   cmake -B build -DBUILD_WORKSHEETS=ON && cmake --build build -- -k && ctest --test-dir build -R worksheet
// Compare with the reference solution in src/ only after you've tried.

// 08_hardware_io / _2_type_safe_register_fields
// Raw bit masks are error-prone: shift the wrong amount and you configure
// the wrong peripheral — silently. C++ templates let you describe each
// register field ONCE, with its offset and width, and have the compiler
// generate the masks and reject impossible values.
//
// This is the idea behind libraries like Kvasir, regbits and modm.

#include <cstdint>
#include <cstdio>

#include "emb/check.hpp"

template <typename Reg, uint32_t Offset, uint32_t Width>
struct Field {
    static_assert(Width > 0 && Offset + Width <= 32, "field does not fit in a 32-bit register");
    static constexpr uint32_t kMask = ((Width == 32) ? 0xFFFF'FFFFU : ((1U << Width) - 1U)) << Offset;

    static uint32_t read() { return (Reg::ref() & kMask) >> Offset; }

    static void write(uint32_t value) {
        // TODO: read-modify-write: clear this field's bits, OR in (value << Offset) & kMask
    }

    // Compile-time checked write: value must fit in Width bits.
    template <uint32_t Value>
    static void write() {
        static_assert(Value < (1ULL << Width), "value too large for this field");
        write(Value);
    }
};

// ----- Describe a (simplified) UART control register ------------------------
inline volatile uint32_t g_fake_uart_cr1 = 0;   // would be *(volatile uint32_t*)0x4001'1000

struct UART_CR1 {
    static volatile uint32_t& ref() { return g_fake_uart_cr1; }
    using UE     = Field<UART_CR1, 0, 1>;   // UART enable
    using RE     = Field<UART_CR1, 2, 1>;   // receiver enable
    using TE     = Field<UART_CR1, 3, 1>;   // transmitter enable
    using PARITY = Field<UART_CR1, 9, 2>;   // 0=none 1=even 2=odd
    using OVER8  = Field<UART_CR1, 15, 1>;  // oversampling by 8
    using DIV    = Field<UART_CR1, 16, 12>; // baud divider (pretend)
};

// Strongly-typed enum for a field's legal values.
enum class Parity : uint32_t { None = 0, Even = 1, Odd = 2 };

void uart_configure(Parity p, uint32_t divider) {
    UART_CR1::UE::write<0>();                 // disable while configuring
    UART_CR1::PARITY::write(static_cast<uint32_t>(p));
    UART_CR1::DIV::write(divider);
    UART_CR1::TE::write<1>();
    UART_CR1::RE::write<1>();
    UART_CR1::UE::write<1>();
}

int main() {
    uart_configure(Parity::Even, 139);

    EMB_CHECK(UART_CR1::UE::read() == 1);
    EMB_CHECK(UART_CR1::TE::read() == 1 && UART_CR1::RE::read() == 1);
    EMB_CHECK(UART_CR1::PARITY::read() == 1);
    EMB_CHECK(UART_CR1::DIV::read() == 139);
    EMB_CHECK(UART_CR1::OVER8::read() == 0);

    // Writing one field must not disturb others.
    UART_CR1::PARITY::write(static_cast<uint32_t>(Parity::Odd));
    EMB_CHECK(UART_CR1::DIV::read() == 139);
    EMB_CHECK(UART_CR1::PARITY::read() == 2);

    // UART_CR1::PARITY::write<4>();   // <- compile error: value too large for a 2-bit field

    static_assert(UART_CR1::DIV::kMask == 0x0FFF'0000U);
    std::printf("CR1 = 0x%08X\n", static_cast<unsigned>(g_fake_uart_cr1));

    return emb::report("08_hardware_io/_2_type_safe_register_fields");
}
