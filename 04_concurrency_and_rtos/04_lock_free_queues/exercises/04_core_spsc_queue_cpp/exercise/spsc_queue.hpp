#pragma once
#include <array>
#include <atomic>
#include <cstddef>
#include <optional>
#include <type_traits>

// TODO: implement the SPSC queue (see the README).
template <typename T, std::size_t N>
class SpscQueue {
public:
    bool try_push(const T& v) {
        (void)v;
        return false;
    }
    std::optional<T> try_pop() { return std::nullopt; }
    std::size_t size_approx() const { return 0; }
    static constexpr std::size_t capacity() { return N; }
};
