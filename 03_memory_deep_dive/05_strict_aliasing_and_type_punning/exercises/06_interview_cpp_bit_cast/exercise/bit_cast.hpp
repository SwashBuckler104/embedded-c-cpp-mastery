#pragma once
#include <cstring>
#include <type_traits>

// TODO: add the size and trivially-copyable checks, and copy the bits.
template <class To, class From>
To my_bit_cast(const From& src) noexcept {
    (void)src;
    return To{};
}
