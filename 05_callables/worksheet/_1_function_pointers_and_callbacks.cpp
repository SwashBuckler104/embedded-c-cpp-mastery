// WORKSHEET — generated from ../src by tools/gen_worksheets.py.
// Replace every `// TODO:` with your own code, then run:
//   cmake -B build -DBUILD_WORKSHEETS=ON && cmake --build build -- -k && ctest --test-dir build -R worksheet
// Compare with the reference solution in src/ only after you've tried.

// 05_callables / _1_function_pointers_and_callbacks
// Java equivalent: functional_interface/_1PredicateTest.java (the idea of
// passing behaviour around)
//
// Before lambdas, and still everywhere in vendor HALs and RTOS APIs, C-style
// callbacks are a function pointer + a `void* context` so the callback can
// find its object. The interrupt vector table itself is an array of
// function pointers.

#include <array>
#include <cstdint>
#include <cstdio>

#include "emb/check.hpp"

// ---- A tiny "vector table" of handlers ------------------------------------
using IrqHandler = void (*)();

uint32_t g_timer_hits = 0;
uint32_t g_uart_hits = 0;

void default_handler() {}
void timer_handler() { ++g_timer_hits; }
void uart_handler() { ++g_uart_hits; }

enum Irq : std::size_t { kTimer = 0, kUart = 1, kDma = 2, kIrqCount };

std::array<IrqHandler, kIrqCount> g_vector_table{default_handler, default_handler, default_handler};

void attach_irq(Irq irq, IrqHandler handler) { g_vector_table[irq] = handler; }

void simulate_irq(Irq irq) { g_vector_table[irq](); }

// ---- HAL-style callback with context --------------------------------------
using RxCallback = void (*)(void* ctx, uint8_t byte);

struct UartDriver {
    RxCallback on_rx = nullptr;
    void* ctx = nullptr;
    void register_rx(RxCallback cb, void* context) {
        on_rx = cb;
        ctx = context;
    }
    void hardware_received(uint8_t b) {   // called from the UART ISR
        if (on_rx != nullptr) {
            on_rx(ctx, b);
        }
    }
};

class LineAssembler {
public:
    // Static trampoline: matches the C signature, forwards to the member function.
    static void rx_trampoline(void* ctx, uint8_t byte) {
        // TODO: cast ctx back to LineAssembler* and call on_byte
    }
    void on_byte(uint8_t b) {
        if (b == '\n') {
            ++lines_;
        } else if (len_ < buf_.size()) {
            buf_[len_++] = static_cast<char>(b);
        }
    }
    uint32_t lines() const { return lines_; }
    std::size_t length() const { return len_; }

private:
    std::array<char, 32> buf_{};
    std::size_t len_ = 0;
    uint32_t lines_ = 0;
};

// ---- A "Predicate" as a function pointer ----------------------------------
using Predicate = bool (*)(int16_t);
bool is_negative(int16_t v) { return v < 0; }
bool is_over_limit(int16_t v) { return v > 1000; }

template <std::size_t N>
std::size_t count_if_fp(const std::array<int16_t, N>& data, Predicate pred) {
    // TODO: count elements for which pred returns true
}

int main() {
    attach_irq(kTimer, timer_handler);
    attach_irq(kUart, uart_handler);
    simulate_irq(kTimer);
    simulate_irq(kTimer);
    simulate_irq(kUart);
    simulate_irq(kDma);  // default handler: does nothing
    EMB_CHECK(g_timer_hits == 2);
    EMB_CHECK(g_uart_hits == 1);

    UartDriver uart;
    LineAssembler assembler;
    uart.register_rx(&LineAssembler::rx_trampoline, &assembler);
    for (char c : {'O', 'K', '\n'}) {
        uart.hardware_received(static_cast<uint8_t>(c));
    }
    EMB_CHECK(assembler.lines() == 1);
    EMB_CHECK(assembler.length() == 2);

    constexpr std::array<int16_t, 6> readings{-5, 20, 1500, 3, -1, 2000};
    EMB_CHECK(count_if_fp(readings, is_negative) == 2);
    EMB_CHECK(count_if_fp(readings, is_over_limit) == 2);

    std::printf("sizeof(function pointer)=%zu\n", sizeof(IrqHandler));
    return emb::report("05_callables/_1_function_pointers_and_callbacks");
}
