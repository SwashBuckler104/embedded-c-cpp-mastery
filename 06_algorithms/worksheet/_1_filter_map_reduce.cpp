// WORKSHEET — generated from ../src by tools/gen_worksheets.py.
// Replace every `// TODO:` with your own code, then run:
//   cmake -B build -DBUILD_WORKSHEETS=ON && cmake --build build -- -k && ctest --test-dir build -R worksheet
// Compare with the reference solution in src/ only after you've tried.

// 06_algorithms / _1_filter_map_reduce
// Java equivalent: streams/_2StreamTest.java
//
// Java Streams              C++ <algorithm> / <numeric>
// ------------------------  -------------------------------------------
// filter(...).collect()     std::copy_if(in, out, pred)
// map(...)                  std::transform(in, out, fn)
// reduce / sum              std::accumulate / std::reduce
// anyMatch/allMatch/none    std::any_of / all_of / none_of
// count(pred)               std::count_if
// min/max                   std::min_element / max_element / minmax_element
// distinct (sorted)         std::sort + std::unique
// limit / skip              iterator arithmetic, or views::take/drop (next file)
//
// The output always goes into memory YOU provide (an array), so nothing allocates.

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <iterator>
#include <numeric>

#include "emb/check.hpp"

struct Reading {
    uint8_t sensor_id;
    int16_t value;      // deci-degrees C
    bool valid;
};

constexpr std::array<Reading, 8> kReadings{{
    {1, 215, true}, {2, -400, false}, {1, 220, true}, {3, 305, true},
    {2, 198, true}, {3, 999, false},  {1, 225, true}, {2, 201, true},
}};

// Copy valid values into `out`, return how many were written.
template <std::size_t N>
std::size_t valid_values(std::array<int16_t, N>& out) {
    // TODO: copy_if on validity, but we need the .value — use a loop or copy_if + transform
}

int main() {
    // filter: keep only valid readings
    std::array<Reading, kReadings.size()> valid{};
    const auto valid_end = std::copy_if(kReadings.begin(), kReadings.end(), valid.begin(),
                                        [](const Reading& r) { return r.valid; });
    const auto n_valid = static_cast<std::size_t>(std::distance(valid.begin(), valid_end));
    EMB_CHECK(n_valid == 6);

    // map: deci-degrees -> whole degrees
    std::array<int16_t, kReadings.size()> whole{};
    std::transform(valid.begin(), valid_end, whole.begin(),
                   [](const Reading& r) { return static_cast<int16_t>(r.value / 10); });
    EMB_CHECK(whole[0] == 21);

    // reduce: average of valid readings (integer maths — no FPU required)
    const int32_t sum = std::accumulate(valid.begin(), valid_end, int32_t{0},
                                        [](int32_t acc, const Reading& r) { return acc + r.value; });
    EMB_CHECK(sum == 215 + 220 + 305 + 198 + 225 + 201);
    std::printf("avg = %ld deci-C\n", static_cast<long>(sum / static_cast<int32_t>(n_valid)));

    // anyMatch / allMatch / noneMatch
    EMB_CHECK(std::any_of(kReadings.begin(), kReadings.end(), [](const Reading& r) { return !r.valid; }));
    EMB_CHECK(!std::all_of(kReadings.begin(), kReadings.end(), [](const Reading& r) { return r.valid; }));
    EMB_CHECK(std::none_of(valid.begin(), valid_end, [](const Reading& r) { return r.value > 500; }));

    // count(pred)
    EMB_CHECK(std::count_if(kReadings.begin(), kReadings.end(),
                            [](const Reading& r) { return r.sensor_id == 1; }) == 3);

    // min & max in one pass
    const auto [lo, hi] = std::minmax_element(valid.begin(), valid_end,
        [](const Reading& a, const Reading& b) { return a.value < b.value; });
    EMB_CHECK(lo->value == 198 && hi->value == 305);

    // distinct sensor ids: sort + unique
    std::array<uint8_t, kReadings.size()> ids{};
    std::transform(kReadings.begin(), kReadings.end(), ids.begin(), [](const Reading& r) { return r.sensor_id; });
    std::sort(ids.begin(), ids.end());
    const auto ids_end = std::unique(ids.begin(), ids.end());
    EMB_CHECK(std::distance(ids.begin(), ids_end) == 3);

    std::array<int16_t, 4> first_four{};
    EMB_CHECK(valid_values(first_four) == 4);    // capped at the output size
    EMB_CHECK(first_four[3] == 198);

    return emb::report("06_algorithms/_1_filter_map_reduce");
}
