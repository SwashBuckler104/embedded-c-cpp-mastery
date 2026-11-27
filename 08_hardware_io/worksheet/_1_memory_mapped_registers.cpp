// WORKSHEET — generated from ../src by tools/gen_worksheets.py.
// Replace every `// TODO:` with your own code, then run:
//   cmake -B build -DBUILD_WORKSHEETS=ON && cmake --build build -- -k && ctest --test-dir build -R worksheet
// Compare with the reference solution in src/ only after you've tried.

// 08_hardware_io / _1_memory_mapped_registers
// Java I/O talks to files and sockets through the OS. Firmware talks to
// hardware directly: each peripheral is a block of "registers" at fixed
// memory addresses. Writing to address 0x4002'0014 might turn on an LED.
//
// On a real STM32 you'd write:
//     auto* gpioa = reinterpret_cast<GpioRegs*>(0x4002'0000);
// Here we point at a simulated block of RAM instead so it runs on your PC.

#include <cstddef>
#include <cstdint>
#include <cstdio>

#include "emb/check.hpp"

// Layout copied from a (simplified) STM32 GPIO datasheet. `volatile` on every
// field: each access must really happen, in order, never cached in a register.
struct GpioRegs {
    volatile uint32_t MODER;    // 0x00 mode: 2 bits per pin (00=input 01=output 10=alt 11=analog)
    volatile uint32_t OTYPER;   // 0x04 output type
    volatile uint32_t OSPEEDR;  // 0x08 speed
    volatile uint32_t PUPDR;    // 0x0C pull-up/down
    volatile uint32_t IDR;      // 0x10 input data (read-only)
    volatile uint32_t ODR;      // 0x14 output data
    volatile uint32_t BSRR;     // 0x18 bit set/reset (write-only, atomic!)
};

static_assert(offsetof(GpioRegs, ODR) == 0x14, "layout must match datasheet");
static_assert(offsetof(GpioRegs, BSRR) == 0x18);

// Simulated peripheral memory.
alignas(4) uint32_t g_fake_gpioa[7]{};
GpioRegs* const GPIOA = reinterpret_cast<GpioRegs*>(g_fake_gpioa);

void pin_mode_output(GpioRegs* port, uint32_t pin) {
    // TODO: clear the 2 mode bits for `pin`, then set them to 0b01
}

// Read-modify-write on ODR is NOT atomic: an interrupt between read and write
// can lose another pin's change. Hardware gives you BSRR for exactly this reason.
void pin_write_rmw(GpioRegs* port, uint32_t pin, bool high) {
    if (high) {
        port->ODR = port->ODR | (1U << pin);
    } else {
        port->ODR = port->ODR & ~(1U << pin);
    }
}

void pin_write_bsrr(GpioRegs* port, uint32_t pin, bool high) {
    // TODO: low half (bits 0-15) sets, high half (bits 16-31) resets
}

// What the hardware does when BSRR is written (we simulate it).
void simulate_bsrr_hardware(GpioRegs* port) {
    const uint32_t v = port->BSRR;
    port->ODR = (port->ODR | (v & 0xFFFFU)) & ~(v >> 16U);
    port->BSRR = 0;
}

bool pin_read(const GpioRegs* port, uint32_t pin) { return (port->IDR & (1U << pin)) != 0U; }

int main() {
    pin_mode_output(GPIOA, 5);                    // PA5 = LED on Nucleo boards
    EMB_CHECK(((GPIOA->MODER >> 10U) & 0b11U) == 0b01U);

    pin_write_rmw(GPIOA, 5, true);
    EMB_CHECK((GPIOA->ODR & (1U << 5U)) != 0U);

    pin_write_bsrr(GPIOA, 5, false);
    simulate_bsrr_hardware(GPIOA);
    EMB_CHECK((GPIOA->ODR & (1U << 5U)) == 0U);

    pin_write_bsrr(GPIOA, 3, true);
    simulate_bsrr_hardware(GPIOA);
    EMB_CHECK(GPIOA->ODR == (1U << 3U));

    g_fake_gpioa[4] = 1U << 13U;                  // pretend the user button (PC13) is pressed
    EMB_CHECK(pin_read(GPIOA, 13));

    std::printf("MODER=0x%08X ODR=0x%08X\n", static_cast<unsigned>(GPIOA->MODER),
                static_cast<unsigned>(GPIOA->ODR));
    return emb::report("08_hardware_io/_1_memory_mapped_registers");
}
