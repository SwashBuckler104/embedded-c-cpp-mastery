// WORKSHEET — generated from ../src by tools/gen_worksheets.py.
// Replace every `// TODO:` with your own code, then run:
//   cmake -B build -DBUILD_WORKSHEETS=ON && cmake --build build -- -k && ctest --test-dir build -R worksheet
// Compare with the reference solution in src/ only after you've tried.

// 06_algorithms / _2_ranges_and_views
// Java equivalent: streams/_1CreateStream.java, _2StreamTest.java, _3FlatMapTest.java
//
// C++20 ranges are the closest thing to Java Streams: lazy pipelines joined
// with `|`. Views don't own or allocate anything — they're just iterators
// that compute on the fly, which makes them fine for firmware.

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <ranges>

#include "emb/check.hpp"

namespace rv = std::views;

struct Packet {
    uint8_t type;
    uint8_t len;
};

int main() {
    constexpr std::array<int, 10> nums{1, 2, 3, 4, 5, 6, 7, 8, 9, 10};

    // Java: nums.stream().filter(x -> x % 2 == 0).map(x -> x * x).limit(3)
    auto evens_squared = nums | rv::filter([](int x) { return x % 2 == 0; })
                              | rv::transform([](int x) { return x * x; })
                              | rv::take(3);
    std::array<int, 3> out{};
    std::ranges::copy(evens_squared, out.begin());
    EMB_CHECK((out == std::array<int, 3>{4, 16, 36}));

    // Java: Stream.iterate(1, x -> x * 2).limit(8)  ->  powers of two
    int pow_sum = 0;
    for (int p : rv::iota(0, 8) | rv::transform([](int i) { return 1 << i; })) {
        pow_sum += p;
    }
    EMB_CHECK(pow_sum == 255);

    // skip + reverse
    std::printf("last 3 reversed: ");
    for (int x : nums | rv::reverse | rv::take(3)) {
        std::printf("%d ", x);
    }
    std::printf("\n");

    // Java flatMap: flatten a 2D array -> rv::join
    constexpr std::array<std::array<uint8_t, 3>, 2> frames{{{1, 2, 3}, {4, 5, 6}}};
    int flat_sum = 0;
    for (uint8_t b : frames | rv::join) {
        flat_sum += b;
    }
    EMB_CHECK(flat_sum == 21);

    // Count bytes payload of all type-2 packets
    constexpr std::array<Packet, 5> pkts{{{1, 10}, {2, 4}, {2, 6}, {3, 8}, {2, 1}}};
    int type2_bytes = 0;
    // TODO: filter by type==2, transform to len, then add each len to type2_bytes
    EMB_CHECK(type2_bytes == 11);

    // Range algorithms: no begin()/end() noise
    std::array<int, 5> data{5, 3, 9, 1, 7};
    std::ranges::sort(data);
    EMB_CHECK(std::ranges::is_sorted(data));
    EMB_CHECK(*std::ranges::max_element(data) == 9);
    EMB_CHECK(std::ranges::find(data, 7) != data.end());

    // Sort structs by a member with a projection (Java: Comparator.comparing(Packet::len))
    auto sorted_pkts = pkts;
    std::ranges::sort(sorted_pkts, {}, &Packet::len);
    EMB_CHECK(sorted_pkts.front().len == 1 && sorted_pkts.back().len == 10);

    return emb::report("06_algorithms/_2_ranges_and_views");
}
