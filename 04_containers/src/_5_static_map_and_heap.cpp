// 04_containers / _5_static_map_and_heap
// Java equivalent: map/TreeMapTest.java, map/EnumMapTest.java,
//                  queue/PriorityQueueMinHeap.java, stack/StackTest.java
//
// Without the heap we still get:
//   - a constexpr sorted-array "map" for lookups known at build time (in flash)
//   - an enum-indexed array (Java EnumMap) — the fastest map there is
//   - a priority queue built with std::push_heap/pop_heap on a std::array
//   - a stack, which is just a StaticVector/array + top index

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <optional>
#include <string_view>
#include <utility>

#include "emb/check.hpp"

// ---- 1. Compile-time sorted map (Java: TreeMap / Map.of) --------------------
struct CommandEntry {
    std::string_view name;
    uint8_t opcode;
};

// Must stay sorted by name; a static_assert below checks it.
constexpr std::array<CommandEntry, 5> kCommands{{
    {"led_off", 0x02},
    {"led_on", 0x01},
    {"read_temp", 0x10},
    {"reset", 0xFF},
    {"sleep", 0x20},
}};

static_assert(std::is_sorted(kCommands.begin(), kCommands.end(),
                             [](const auto& a, const auto& b) { return a.name < b.name; }));

constexpr std::optional<uint8_t> lookup_opcode(std::string_view name) {
    // >>> SOLUTION: binary search with std::lower_bound on name
    const auto it = std::lower_bound(kCommands.begin(), kCommands.end(), name,
                                     [](const CommandEntry& e, std::string_view n) { return e.name < n; });
    if (it != kCommands.end() && it->name == name) {
        return it->opcode;
    }
    return std::nullopt;
    // <<< SOLUTION
}
static_assert(lookup_opcode("reset") == 0xFF);

// ---- 2. Enum-indexed array (Java: EnumMap) ---------------------------------
enum class Channel : uint8_t { Temp, Humidity, Pressure, Count };

template <typename V>
class ChannelMap {
public:
    V& operator[](Channel c) { return data_[static_cast<std::size_t>(c)]; }

private:
    std::array<V, static_cast<std::size_t>(Channel::Count)> data_{};
};

// ---- 3. Fixed priority queue (Java: PriorityQueue) -------------------------
template <typename T, std::size_t N, typename Compare = std::less<T>>
class StaticPriorityQueue {
public:
    bool push(const T& v) {
        if (size_ == N) {
            return false;
        }
        data_[size_++] = v;
        std::push_heap(data_.begin(), data_.begin() + static_cast<std::ptrdiff_t>(size_), Compare{});
        return true;
    }
    std::optional<T> pop() {
        // >>> SOLUTION: pop_heap moves the top to the end of the range; take it
        if (size_ == 0) {
            return std::nullopt;
        }
        std::pop_heap(data_.begin(), data_.begin() + static_cast<std::ptrdiff_t>(size_), Compare{});
        return data_[--size_];
        // <<< SOLUTION
    }
    bool empty() const { return size_ == 0; }

private:
    std::array<T, N> data_{};
    std::size_t size_ = 0;
};

int main() {
    EMB_CHECK(lookup_opcode("led_on") == 0x01);
    EMB_CHECK(lookup_opcode("sleep") == 0x20);
    EMB_CHECK(!lookup_opcode("format_disk").has_value());

    ChannelMap<int16_t> latest;
    latest[Channel::Temp] = 245;      // 24.5 C in deci-degrees
    latest[Channel::Humidity] = 610;
    EMB_CHECK(latest[Channel::Temp] == 245);
    EMB_CHECK(latest[Channel::Pressure] == 0);

    // Max-heap by default (std::less), like PriorityQueueMaxHeap.java
    StaticPriorityQueue<int, 8> maxq;
    for (int v : {5, 1, 9, 3}) { maxq.push(v); }
    EMB_CHECK(maxq.pop() == 9);

    // Min-heap with std::greater (Java default PriorityQueue): next timer to expire
    using Deadline = std::pair<uint32_t, uint8_t>;  // (tick, timer id)
    StaticPriorityQueue<Deadline, 8, std::greater<Deadline>> timers;
    timers.push({1500, 1});
    timers.push({200, 2});
    timers.push({900, 3});
    std::printf("timer order: ");
    while (auto t = timers.pop()) {
        std::printf("id%u@%u ", t->second, static_cast<unsigned>(t->first));
    }
    std::printf("\n");

    StaticPriorityQueue<Deadline, 8, std::greater<Deadline>> t2;
    t2.push({1500, 1});
    t2.push({200, 2});
    EMB_CHECK(t2.pop()->second == 2);

    return emb::report("04_containers/_5_static_map_and_heap");
}
