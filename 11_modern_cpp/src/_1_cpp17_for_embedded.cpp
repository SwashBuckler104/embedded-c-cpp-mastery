// 11_modern_cpp / _1_cpp17_for_embedded
// Java equivalent: 11_modern_java (var, records, switch expressions...)
//
// C++17 features that are especially useful (and zero-cost) on microcontrollers:
//   auto + structured bindings  (~ Java `var` + record deconstruction)
//   if constexpr                (compile-time branching, unused code is not even compiled)
//   inline variables            (header-only constants/registers without ODR headaches)
//   std::optional / std::variant (Java Optional / sealed types)
//   fold expressions            (variadic templates without recursion)
//   [[nodiscard]], [[maybe_unused]], [[fallthrough]]

#include <array>
#include <cstdint>
#include <cstdio>
#include <optional>
#include <type_traits>
#include <variant>

#include "emb/check.hpp"

// inline variable: one definition even if this lived in a header included everywhere
inline constexpr uint32_t kFirmwareVersion = 0x01'02'03;

// if constexpr: one function, different code per type, decided at compile time.
template <typename T>
constexpr uint8_t bytes_on_wire(T) {
    if constexpr (std::is_same_v<T, bool>) {
        return 1;
    } else if constexpr (std::is_integral_v<T>) {
        return static_cast<uint8_t>(sizeof(T));
    } else {
        static_assert(std::is_floating_point_v<T>, "unsupported type");
        return 4;   // floats are sent as float32 regardless
    }
}

// Fold expression: OR together any number of bit positions.
template <typename... Bits>
constexpr uint32_t mask_of(Bits... bits) {
    // >>> SOLUTION: ((1U << bits) | ...)
    return ((1U << static_cast<uint32_t>(bits)) | ... | 0U);
    // <<< SOLUTION
}
static_assert(mask_of(0, 3, 5) == 0b101001);

// std::variant: a type-safe union (Java sealed interface + records).
struct ButtonPressed { uint8_t id; };
struct TempReading { int16_t deci_c; };
struct LowBattery { uint16_t mv; };
using Event = std::variant<ButtonPressed, TempReading, LowBattery>;

// Overload helper for visiting variants with lambdas.
template <class... Ts> struct Overloaded : Ts... { using Ts::operator()...; };
template <class... Ts> Overloaded(Ts...) -> Overloaded<Ts...>;

int handle(const Event& e) {
    // >>> SOLUTION: std::visit with Overloaded lambdas: button -> 100+id, temp -> deci_c, battery -> -1
    return std::visit(Overloaded{
                          [](const ButtonPressed& b) { return 100 + b.id; },
                          [](const TempReading& t) { return static_cast<int>(t.deci_c); },
                          [](const LowBattery&) { return -1; },
                      },
                      e);
    // <<< SOLUTION
}

struct MinMax {
    int16_t min;
    int16_t max;
};

template <std::size_t N>
constexpr MinMax min_max(const std::array<int16_t, N>& a) {
    MinMax r{a[0], a[0]};
    for (auto v : a) {
        if (v < r.min) { r.min = v; }
        if (v > r.max) { r.max = v; }
    }
    return r;
}

int main() {
    EMB_CHECK(kFirmwareVersion == 0x010203);

    static_assert(bytes_on_wire(true) == 1);
    static_assert(bytes_on_wire(uint16_t{}) == 2);
    static_assert(bytes_on_wire(3.14) == 4);

    // Structured bindings (Java 21 record patterns: `if (o instanceof Point(int x, int y))`)
    constexpr std::array<int16_t, 5> temps{215, 198, 240, 205, 233};
    const auto [lo, hi] = min_max(temps);
    EMB_CHECK(lo == 198 && hi == 240);

    // if with initializer: scope the variable to the if
    if (const auto found = std::optional<uint8_t>{0x48}; found.has_value()) {
        EMB_CHECK(*found == 0x48);
    }

    EMB_CHECK(handle(ButtonPressed{2}) == 102);
    EMB_CHECK(handle(TempReading{245}) == 245);
    EMB_CHECK(handle(LowBattery{3300}) == -1);
    std::printf("sizeof(Event variant)=%zu (largest alternative + tag, no heap)\n", sizeof(Event));

    [[maybe_unused]] const int debug_only = 42;   // no unused-variable warning in release builds

    return emb::report("11_modern_cpp/_1_cpp17_for_embedded");
}
