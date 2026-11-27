// 07_error_handling / _3_asserts_and_fault_handling
// Two kinds of errors:
//   1. Expected runtime errors (sensor unplugged, CRC bad)  -> return codes / Result
//   2. Programming bugs (null pointer, index out of range)  -> assert, then a safe reaction
//
// On a device there's no console to print a stack trace. A typical assert
// handler records WHERE it failed (file/line) into memory that survives a
// reset (".noinit" RAM or flash), then resets the chip. On next boot the
// firmware reports the crash. This file simulates that flow.

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "emb/check.hpp"

// ---- Compile-time asserts: the cheapest bugs to fix -------------------------
struct RegisterMap {
    uint32_t ctrl;
    uint32_t status;
    uint32_t data;
};
static_assert(sizeof(RegisterMap) == 12, "register map must match the datasheet layout");
static_assert(offsetof(RegisterMap, data) == 0x08, "DATA register lives at offset 0x08");

// ---- Runtime assert with a crash record ------------------------------------
struct CrashRecord {
    uint32_t magic;          // 0xDEADC0DE when valid
    uint32_t line;
    char file[24];
    uint32_t reset_count;
};

// On real hardware: __attribute__((section(".noinit"))) so it survives reset.
CrashRecord g_crash{};
bool g_reset_requested = false;

void system_reset() {
    // Real MCU: NVIC_SystemReset(); never returns.
    g_reset_requested = true;
}

void assert_failed(const char* file, uint32_t line) {
    // >>> SOLUTION: fill g_crash (magic, line, truncated file name, ++reset_count) then call system_reset()
    g_crash.magic = 0xDEADC0DE;
    g_crash.line = line;
    std::strncpy(g_crash.file, file, sizeof(g_crash.file) - 1);
    g_crash.file[sizeof(g_crash.file) - 1] = '\0';
    ++g_crash.reset_count;
    system_reset();
    // <<< SOLUTION
}

#define EMB_ASSERT(cond)                                                    \
    do {                                                                    \
        if (!(cond)) { assert_failed(__FILE_NAME__, __LINE__); }            \
    } while (0)

// ---- Watchdog: the last line of defence ------------------------------------
// If the main loop hangs, the watchdog isn't "kicked" and it resets the MCU.
class Watchdog {
public:
    explicit Watchdog(uint32_t timeout_ticks) : timeout_(timeout_ticks) {}
    void kick() { counter_ = 0; }
    // Called by a hardware timer each tick. Returns true if it fired.
    bool tick() {
        // >>> SOLUTION: increment counter_, return true once it reaches timeout_
        return ++counter_ >= timeout_;
        // <<< SOLUTION
    }

private:
    uint32_t timeout_;
    uint32_t counter_ = 0;
};

uint8_t g_buffer[8]{};

void write_buffer(std::size_t index, uint8_t value) {
    EMB_ASSERT(index < sizeof(g_buffer));
    if (index < sizeof(g_buffer)) {   // still guard: asserts may be compiled out in release
        g_buffer[index] = value;
    }
}

int main() {
    write_buffer(3, 0xAA);
    EMB_CHECK(!g_reset_requested);

    write_buffer(42, 0xBB);           // bug! out of range
    EMB_CHECK(g_reset_requested);
    EMB_CHECK(g_crash.magic == 0xDEADC0DE);
    std::printf("crash record: %s:%u (resets=%u)\n", g_crash.file,
                static_cast<unsigned>(g_crash.line), static_cast<unsigned>(g_crash.reset_count));

    Watchdog wdt(5);
    for (int i = 0; i < 20; ++i) {   // healthy loop: kicks every iteration
        wdt.kick();
        EMB_CHECK(!wdt.tick());
    }
    bool fired = false;
    for (int i = 0; i < 10 && !fired; ++i) {  // "hung" loop: no kicks
        fired = wdt.tick();
    }
    EMB_CHECK(fired);

    return emb::report("07_error_handling/_3_asserts_and_fault_handling");
}
