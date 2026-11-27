// WORKSHEET — generated from ../src by tools/gen_worksheets.py.
// Replace every `// TODO:` with your own code, then run:
//   cmake -B build -DBUILD_WORKSHEETS=ON && cmake --build build -- -k && ctest --test-dir build -R worksheet
// Compare with the reference solution in src/ only after you've tried.

// 06_algorithms / _3_grouping_and_histograms
// Java equivalent: streams/_4TestCollectors.java (groupingBy, partitioningBy, counting)
//
// Collectors.groupingBy builds a HashMap — heap. On a microcontroller, when the
// keys are small integers or enums, a plain array indexed by key IS the map.
// std::partition does partitioningBy in place.

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>

#include "emb/check.hpp"

enum class Level : uint8_t { Debug, Info, Warn, Error, Count };

struct LogEntry {
    Level level;
    uint16_t code;
};

constexpr std::array<LogEntry, 9> kLog{{
    {Level::Info, 100}, {Level::Warn, 201}, {Level::Info, 101}, {Level::Error, 500},
    {Level::Debug, 1},  {Level::Info, 102}, {Level::Warn, 202}, {Level::Error, 501},
    {Level::Info, 103},
}};

constexpr std::size_t kLevels = static_cast<std::size_t>(Level::Count);

// Java: groupingBy(LogEntry::level, counting())
constexpr std::array<uint16_t, kLevels> count_by_level() {
    std::array<uint16_t, kLevels> counts{};
    // TODO: increment counts[level] for every entry
    return counts;
}

// Computed at compile time — the "report" costs nothing at runtime.
constexpr auto kCounts = count_by_level();
static_assert(kCounts[static_cast<std::size_t>(Level::Info)] == 4);

// ADC histogram: 12-bit samples into 8 buckets (512 counts each).
template <std::size_t Buckets, std::size_t N>
std::array<uint16_t, Buckets> histogram(const std::array<uint16_t, N>& samples, uint16_t max_value) {
    std::array<uint16_t, Buckets> h{};
    const uint32_t width = (static_cast<uint32_t>(max_value) + 1U) / Buckets;
    for (uint16_t s : samples) {
        // TODO: bucket = s / width, clamp to last bucket
    }
    return h;
}

int main() {
    const char* names[] = {"DEBUG", "INFO", "WARN", "ERROR"};
    for (std::size_t i = 0; i < kLevels; ++i) {
        std::printf("%-5s : %u\n", names[i], kCounts[i]);
    }
    EMB_CHECK(kCounts[static_cast<std::size_t>(Level::Error)] == 2);
    EMB_CHECK(kCounts[static_cast<std::size_t>(Level::Debug)] == 1);

    // Java: partitioningBy(e -> e.level >= WARN) — in place, no extra memory.
    auto log = kLog;
    const auto split = std::stable_partition(log.begin(), log.end(),
                                             [](const LogEntry& e) { return e.level >= Level::Warn; });
    EMB_CHECK(std::distance(log.begin(), split) == 4);
    EMB_CHECK(log[0].code == 201);        // stable: original order kept within each side

    constexpr std::array<uint16_t, 10> adc{0, 100, 600, 1100, 2048, 2049, 3000, 4000, 4095, 511};
    const auto h = histogram<8>(adc, 4095);
    EMB_CHECK(h[0] == 3);   // 0, 100, 511
    EMB_CHECK(h[1] == 1);   // 600
    EMB_CHECK(h[7] == 2);   // 4000, 4095

    return emb::report("06_algorithms/_3_grouping_and_histograms");
}
