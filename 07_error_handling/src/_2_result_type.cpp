// 07_error_handling / _2_result_type
// Returning a status AND a value is awkward with out-parameters. A Result<T, E>
// (like Rust's Result, or C++23 std::expected) holds either a value or an
// error. No exceptions, no heap, and the type system forces you to check.
//
// std::optional<T> (C++17) covers the simpler "value or nothing" case —
// it's the Java Optional equivalent.

#include <cstdint>
#include <cstdio>
#include <optional>
#include <utility>

#include "emb/check.hpp"

enum class SensorError : uint8_t { NotConnected, CrcMismatch, OutOfRange };

template <typename T, typename E>
class [[nodiscard]] Result {
public:
    static Result ok(T value) { return Result(std::move(value)); }
    static Result err(E error) { return Result(error, 0); }

    bool has_value() const { return ok_; }
    explicit operator bool() const { return ok_; }

    // Accessing the wrong side is a programming bug; on a MCU you'd trap/assert here.
    const T& value() const { return value_; }
    E error() const { return error_; }

    T value_or(T fallback) const { return ok_ ? value_ : fallback; }

    // Chain a transformation only when OK (like Optional.map / expected::transform).
    template <typename Fn>
    auto map(Fn fn) const -> Result<decltype(fn(std::declval<T>())), E> {
        using U = decltype(fn(std::declval<T>()));
        // >>> SOLUTION: if ok, wrap fn(value_) in Result<U,E>::ok, else forward the error
        if (ok_) {
            return Result<U, E>::ok(fn(value_));
        }
        return Result<U, E>::err(error_);
        // <<< SOLUTION
    }

private:
    explicit Result(T v) : value_(std::move(v)), ok_(true) {}
    Result(E e, int) : error_(e), ok_(false) {}

    T value_{};
    E error_{};
    bool ok_;
};

// Simulated raw frame from a sensor: [hi, lo, crc]
struct Frame {
    uint8_t hi, lo, crc;
};

Result<int16_t, SensorError> decode(const std::optional<Frame>& frame) {
    // >>> SOLUTION: NotConnected if no frame; CrcMismatch if (hi ^ lo) != crc; OutOfRange if > 1250; else ok
    if (!frame) {
        return Result<int16_t, SensorError>::err(SensorError::NotConnected);
    }
    if (static_cast<uint8_t>(frame->hi ^ frame->lo) != frame->crc) {
        return Result<int16_t, SensorError>::err(SensorError::CrcMismatch);
    }
    const auto raw = static_cast<int16_t>((frame->hi << 8) | frame->lo);
    if (raw > 1250) {
        return Result<int16_t, SensorError>::err(SensorError::OutOfRange);
    }
    return Result<int16_t, SensorError>::ok(raw);
    // <<< SOLUTION
}

// std::optional: "maybe a value" (Java Optional).
std::optional<uint8_t> find_device(uint8_t start, uint8_t end, uint8_t present) {
    for (uint16_t a = start; a <= end; ++a) {
        if (a == present) {
            return static_cast<uint8_t>(a);
        }
    }
    return std::nullopt;
}

int main() {
    const auto good = decode(Frame{0x00, 0xF5, 0xF5});          // 245 deci-C
    EMB_CHECK(good.has_value() && good.value() == 245);

    const auto bad_crc = decode(Frame{0x00, 0xF5, 0x00});
    EMB_CHECK(!bad_crc && bad_crc.error() == SensorError::CrcMismatch);

    const auto missing = decode(std::nullopt);
    EMB_CHECK(missing.error() == SensorError::NotConnected);
    EMB_CHECK(missing.value_or(-1) == -1);

    const auto too_hot = decode(Frame{0x05, 0x00, 0x05});        // 1280
    EMB_CHECK(too_hot.error() == SensorError::OutOfRange);

    // map: convert deci-C to whole C only when decoding succeeded
    const auto whole = good.map([](int16_t d) { return d / 10; });
    EMB_CHECK(whole && whole.value() == 24);
    const auto whole_bad = bad_crc.map([](int16_t d) { return d / 10; });
    EMB_CHECK(!whole_bad && whole_bad.error() == SensorError::CrcMismatch);

    const auto dev = find_device(0x08, 0x77, 0x3C);
    EMB_CHECK(dev.has_value() && *dev == 0x3C);
    EMB_CHECK(!find_device(0x08, 0x10, 0x3C).has_value());
    std::printf("found OLED at 0x%02X\n", dev.value_or(0));

    return emb::report("07_error_handling/_2_result_type");
}
