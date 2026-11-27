// 04_containers / _1_std_array_basics
// Java equivalent: list/Arrays.java, CreateList.java, InbuiltSortTest.java
//
// std::array<T, N> is THE embedded container: fixed size, lives on the stack
// or in static memory, zero overhead over a C array, but knows its size and
// works with every <algorithm>.
//
// Containers that allocate (std::vector, std::list, std::map, std::string,
// std::unordered_map...) are usually banned in firmware because heap
// fragmentation on a 64 KB device is a time bomb.

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <numeric>

#include "emb/check.hpp"

// Find the index of the largest ADC sample (Java: loop with max tracking).
template <std::size_t N>
std::size_t index_of_max(const std::array<uint16_t, N>& samples) {
    // >>> SOLUTION: use std::max_element and std::distance
    const auto it = std::max_element(samples.begin(), samples.end());
    return static_cast<std::size_t>(std::distance(samples.begin(), it));
    // <<< SOLUTION
}

// Median of an odd-sized window — a classic glitch filter for noisy sensors.
template <std::size_t N>
uint16_t median(std::array<uint16_t, N> window) {   // by value: we sort a copy
    static_assert(N % 2 == 1, "use an odd window size");
    // >>> SOLUTION: std::nth_element to put the middle element in place (O(N))
    auto mid = window.begin() + N / 2;
    std::nth_element(window.begin(), mid, window.end());
    return *mid;
    // <<< SOLUTION
}

int main() {
    // Creation (Java: int[] a = {..} / List.of(..))
    std::array<uint16_t, 8> adc{512, 600, 4095, 10, 700, 650, 640, 630};
    std::array<int, 5> zeros{};                   // value-initialised: all 0
    constexpr std::array<uint8_t, 4> kMagic{0xDE, 0xAD, 0xBE, 0xEF};

    EMB_CHECK(adc.size() == 8);
    EMB_CHECK(zeros[4] == 0);
    EMB_CHECK(kMagic.front() == 0xDE && kMagic.back() == 0xEF);

    // .at() does bounds checking; with -fno-exceptions an out-of-range .at()
    // calls std::abort(). operator[] does NOT check — same as a C array.

    EMB_CHECK(index_of_max(adc) == 2);
    EMB_CHECK(median(std::array<uint16_t, 5>{100, 4095, 102, 101, 0}) == 101);

    // Sum (Java: Arrays.stream(a).sum())
    const uint32_t total = std::accumulate(adc.begin(), adc.end(), uint32_t{0});
    EMB_CHECK(total == 7837);

    // Sort ascending / descending (Java: Arrays.sort / Collections.reverseOrder)
    auto sorted = adc;
    std::sort(sorted.begin(), sorted.end());
    EMB_CHECK(sorted.front() == 10 && sorted.back() == 4095);
    std::sort(sorted.begin(), sorted.end(), std::greater<>{});
    EMB_CHECK(sorted.front() == 4095);

    // Binary search on sorted data (Java: Arrays.binarySearch)
    std::sort(sorted.begin(), sorted.end());
    EMB_CHECK(std::binary_search(sorted.begin(), sorted.end(), uint16_t{640}));

    // Fill / compare
    zeros.fill(7);
    EMB_CHECK(std::all_of(zeros.begin(), zeros.end(), [](int v) { return v == 7; }));

    // 2D array (Java: int[][] matrix) — contiguous in memory, row-major.
    std::array<std::array<int8_t, 3>, 2> matrix{{{1, 2, 3}, {4, 5, 6}}};
    int sum2d = 0;
    for (const auto& row : matrix) {
        for (int8_t v : row) {
            sum2d += v;
        }
    }
    EMB_CHECK(sum2d == 21);
    std::printf("sizeof(matrix)=%zu bytes, no hidden header (Java arrays have ~16)\n", sizeof(matrix));

    return emb::report("04_containers/_1_std_array_basics");
}
