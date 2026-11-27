// 12_design_patterns / builder / _1_uart_config_builder
// Java equivalent: builder/_1BuilderPatternDemo.java, _2Student.java
//
// Same goals as the Java Student/StudentBuilder:
//   - no object unless all validations pass
//   - no confusing constructor with many same-typed parameters
//   - the built object is immutable
// Embedded twist: the builder is `constexpr`, so for a config known at build
// time, validation happens AT COMPILE TIME — an invalid baud rate is a build
// error, not a field failure. (Designated initialisers in 11_modern_cpp are
// the lightweight alternative when you don't need validation.)

#include <cstdint>
#include <cstdio>
#include <optional>

#include "emb/check.hpp"

enum class Parity : uint8_t { None, Even, Odd };

class UartConfig {
public:
    class Builder;

    constexpr uint32_t baud() const { return baud_; }
    constexpr uint8_t data_bits() const { return data_bits_; }
    constexpr Parity parity() const { return parity_; }
    constexpr uint8_t stop_bits() const { return stop_bits_; }
    constexpr uint32_t divider() const { return divider_; }

private:
    // Only the builder can construct (Java: private Student(StudentBuilder b)).
    constexpr UartConfig(uint32_t baud, uint8_t bits, Parity p, uint8_t stop, uint32_t div)
        : baud_(baud), data_bits_(bits), parity_(p), stop_bits_(stop), divider_(div) {}

    const uint32_t baud_;
    const uint8_t data_bits_;
    const Parity parity_;
    const uint8_t stop_bits_;
    const uint32_t divider_;
};

class UartConfig::Builder {
public:
    constexpr explicit Builder(uint32_t clock_hz) : clock_hz_(clock_hz) {}

    constexpr Builder& baud(uint32_t b) { baud_ = b; return *this; }
    constexpr Builder& data_bits(uint8_t b) { data_bits_ = b; return *this; }
    constexpr Builder& parity(Parity p) { parity_ = p; return *this; }
    constexpr Builder& stop_bits(uint8_t s) { stop_bits_ = s; return *this; }

    // Returns nullopt if invalid (runtime-friendly, like returning null / throwing in Java).
    constexpr std::optional<UartConfig> build() const {
        // >>> SOLUTION: validate (baud 1200..921600, data bits 7..9, stop bits 1..2),
        //               compute divider = round(clock/(16*baud)), reject if baud error > 3%
        if (baud_ < 1200 || baud_ > 921'600) { return std::nullopt; }
        if (data_bits_ < 7 || data_bits_ > 9) { return std::nullopt; }
        if (stop_bits_ < 1 || stop_bits_ > 2) { return std::nullopt; }
        const uint32_t div = (clock_hz_ + 8U * baud_) / (16U * baud_);
        if (div == 0) { return std::nullopt; }
        const uint32_t actual = clock_hz_ / (16U * div);
        const uint32_t err = actual > baud_ ? actual - baud_ : baud_ - actual;
        if (err * 100U > baud_ * 3U) { return std::nullopt; }
        return UartConfig(baud_, data_bits_, parity_, stop_bits_, div);
        // <<< SOLUTION
    }

private:
    uint32_t clock_hz_;
    uint32_t baud_ = 115200;
    uint8_t data_bits_ = 8;
    Parity parity_ = Parity::None;
    uint8_t stop_bits_ = 1;
};

// Compile-time validated config: if the builder returns nullopt, `.value()` in a
// constant expression fails to compile. Try changing 48'000'000 to 16'000'000:
// 115200 baud from 16 MHz with 16x oversampling gives 3.5 % error -> build error!
constexpr UartConfig kDebugUart = UartConfig::Builder(48'000'000).baud(115200).build().value();
static_assert(kDebugUart.divider() == 26);

constexpr UartConfig kGpsUart =
    UartConfig::Builder(16'000'000).baud(9600).parity(Parity::Even).stop_bits(1).build().value();
static_assert(kGpsUart.divider() == 104);

int main() {
    EMB_CHECK(kDebugUart.baud() == 115200 && kDebugUart.data_bits() == 8);
    EMB_CHECK(kGpsUart.parity() == Parity::Even);

    // Runtime validation (e.g. baud rate typed by a user over a console)
    EMB_CHECK(!UartConfig::Builder(16'000'000).baud(50).build().has_value());          // too slow
    EMB_CHECK(!UartConfig::Builder(16'000'000).data_bits(5).build().has_value());      // bad bits
    EMB_CHECK(!UartConfig::Builder(1'000'000).baud(115200).build().has_value());       // >3% baud error

    const auto cfg = UartConfig::Builder(48'000'000).baud(230'400).build();
    EMB_CHECK(cfg.has_value());
    std::printf("230400 @ 48MHz -> divider %u\n", static_cast<unsigned>(cfg->divider()));
    EMB_CHECK(!UartConfig::Builder(48'000'000).baud(921'600).build().has_value());     // 8.5% error

    // cfg->baud_ = 1;   // <- won't compile: immutable, no setters, private const fields
    return emb::report("12_design_patterns/builder/_1_uart_config_builder");
}
