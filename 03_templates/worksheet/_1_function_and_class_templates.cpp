// WORKSHEET — generated from ../src by tools/gen_worksheets.py.
// Replace every `// TODO:` with your own code, then run:
//   cmake -B build -DBUILD_WORKSHEETS=ON && cmake --build build -- -k && ctest --test-dir build -R worksheet
// Compare with the reference solution in src/ only after you've tried.

// 03_templates / _1_function_and_class_templates
// Java equivalent: helpers/Pair.java, Interval.java, LinkedNode.java
//
// Java generics use type erasure: one compiled class, objects boxed.
// C++ templates generate a specialised copy per type: no boxing, can hold
// primitives directly, and can take VALUES as parameters (e.g. buffer size),
// which is how fixed-capacity containers avoid the heap.

#include <array>
#include <cstdint>
#include <cstdio>

#include "emb/check.hpp"

// Java: class Pair<K, V>
template <typename K, typename V>
struct Pair {
    K key;
    V value;
};

// Java: record Interval(int start, int end) — generic over the numeric type here.
template <typename T>
struct Interval {
    T start;
    T end;
    constexpr bool contains(T x) const { return start <= x && x <= end; }
    constexpr bool overlaps(const Interval& other) const {
        // TODO: intervals overlap if each starts before the other ends
    }
};

// Function template (Java: static <T extends Comparable<T>> T max(T a, T b)).
template <typename T>
constexpr const T& max_of(const T& a, const T& b) {
    return (a < b) ? b : a;
}

// Clamp a sensor reading into range.
template <typename T>
constexpr T clamp_to(T value, T lo, T hi) {
    // TODO: return lo if below, hi if above, else value
}

// Non-type template parameter: the size is part of the type. No heap needed.
template <typename T, std::size_t Capacity>
class MovingAverage {
public:
    void push(T sample) {
        sum_ -= samples_[index_];
        samples_[index_] = sample;
        sum_ += sample;
        index_ = (index_ + 1) % Capacity;
        if (count_ < Capacity) {
            ++count_;
        }
    }
    T average() const { return count_ == 0 ? T{} : static_cast<T>(sum_ / static_cast<T>(count_)); }

private:
    std::array<T, Capacity> samples_{};
    T sum_{};
    std::size_t index_ = 0;
    std::size_t count_ = 0;
};

int main() {
    Pair<const char*, uint16_t> reg{"CTRL", 0x0040};
    EMB_CHECK(reg.value == 0x40);

    constexpr Interval<int16_t> safe_temp{-20, 85};
    static_assert(safe_temp.contains(25));
    EMB_CHECK(!safe_temp.contains(int16_t{100}));
    EMB_CHECK(safe_temp.overlaps(Interval<int16_t>{80, 120}));
    EMB_CHECK(!safe_temp.overlaps(Interval<int16_t>{90, 120}));

    EMB_CHECK(max_of(3, 7) == 7);
    EMB_CHECK(max_of(2.5F, 1.5F) == 2.5F);
    EMB_CHECK(clamp_to(4200, 0, 4095) == 4095);   // 12-bit DAC range
    EMB_CHECK(clamp_to(-3, 0, 4095) == 0);

    MovingAverage<int32_t, 4> avg;
    for (int32_t s : {10, 20, 30, 40, 50}) {
        avg.push(s);
    }
    std::printf("moving average of last 4 = %ld\n", static_cast<long>(avg.average()));
    EMB_CHECK(avg.average() == 35);
    static_assert(sizeof(MovingAverage<int16_t, 8>) < sizeof(MovingAverage<int16_t, 64>));

    return emb::report("03_templates/_1_function_and_class_templates");
}
