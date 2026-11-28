#pragma once
#include <cstring>
#include <type_traits>

// Well-defined reinterpretation of an object's bits for C++11..17.
// Requirements: equal sizes, both trivially copyable, To default-constructible.
template <class To, class From>
To my_bit_cast(const From& src) noexcept {
    static_assert(sizeof(To) == sizeof(From), "bit_cast requires equal sizes");
    static_assert(std::is_trivially_copyable_v<From>, "source must be trivially copyable");
    static_assert(std::is_trivially_copyable_v<To>, "destination must be trivially copyable");
    static_assert(std::is_default_constructible_v<To>, "this version needs a default-constructible To");
    To dst;
    std::memcpy(&dst, &src, sizeof(To));
    return dst;
}
