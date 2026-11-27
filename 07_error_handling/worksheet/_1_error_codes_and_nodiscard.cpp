// WORKSHEET — generated from ../src by tools/gen_worksheets.py.
// Replace every `// TODO:` with your own code, then run:
//   cmake -B build -DBUILD_WORKSHEETS=ON && cmake --build build -- -k && ctest --test-dir build -R worksheet
// Compare with the reference solution in src/ only after you've tried.

// 07_error_handling / _1_error_codes_and_nodiscard
// Java: checked exceptions force the caller to handle errors.
// Embedded C++ is usually compiled with -fno-exceptions (smaller code,
// predictable timing), so errors become RETURN VALUES. [[nodiscard]] is how
// we get the "you must handle this" guarantee back — at compile time.

#include <cstdint>
#include <cstdio>

#include "emb/check.hpp"

enum class [[nodiscard]] Status : uint8_t {
    Ok,
    Timeout,
    Nack,          // I2C device didn't acknowledge
    BusBusy,
    InvalidArg,
};

constexpr const char* to_string(Status s) {
    switch (s) {
        case Status::Ok:         return "Ok";
        case Status::Timeout:    return "Timeout";
        case Status::Nack:       return "Nack";
        case Status::BusBusy:    return "BusBusy";
        case Status::InvalidArg: return "InvalidArg";
    }
    return "?";   // unreachable, keeps -Wreturn-type quiet
}

// Simulated I2C bus: device 0x48 exists, everything else NACKs.
struct I2cBus {
    bool busy = false;
    Status write(uint8_t addr, uint8_t reg, uint8_t value) {
        (void)reg;
        (void)value;
        if (busy) { return Status::BusBusy; }
        if (addr > 0x7F) { return Status::InvalidArg; }
        if (addr != 0x48) { return Status::Nack; }
        return Status::Ok;
    }
};

// Propagate errors upward — the manual version of "throws".
#define TRY(expr)                                   \
    do {                                            \
        const Status _s = (expr);                   \
        if (_s != Status::Ok) { return _s; }        \
    } while (0)

Status configure_sensor(I2cBus& bus, uint8_t addr) {
    // TODO: write 3 config registers (0x01=0x60, 0x02=0x4B, 0x03=0x50), stop at first error using TRY
}

// Retry transient errors (BusBusy), give up on permanent ones (Nack).
Status write_with_retry(I2cBus& bus, uint8_t addr, uint8_t reg, uint8_t value, int attempts) {
    Status s = Status::Timeout;
    for (int i = 0; i < attempts; ++i) {
        s = bus.write(addr, reg, value);
        if (s != Status::BusBusy) {
            return s;
        }
        if (i == 1) {
            bus.busy = false;   // pretend the other master released the bus
        }
    }
    return s;
}

int main() {
    I2cBus bus;
    EMB_CHECK(configure_sensor(bus, 0x48) == Status::Ok);
    EMB_CHECK(configure_sensor(bus, 0x49) == Status::Nack);
    EMB_CHECK(configure_sensor(bus, 0xFF) == Status::InvalidArg);

    bus.busy = true;
    EMB_CHECK(write_with_retry(bus, 0x48, 0x00, 0x00, 5) == Status::Ok);

    const Status s = configure_sensor(bus, 0x10);
    std::printf("configure 0x10 -> %s\n", to_string(s));

    // configure_sensor(bus, 0x48);   // <- warning (error with -Werror): ignoring [[nodiscard]] value

    return emb::report("07_error_handling/_1_error_codes_and_nodiscard");
}
