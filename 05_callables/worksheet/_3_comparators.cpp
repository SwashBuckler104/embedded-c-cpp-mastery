// WORKSHEET — generated from ../src by tools/gen_worksheets.py.
// Replace every `// TODO:` with your own code, then run:
//   cmake -B build -DBUILD_WORKSHEETS=ON && cmake --build build -- -k && ctest --test-dir build -R worksheet
// Compare with the reference solution in src/ only after you've tried.

// 05_callables / _3_comparators
// Java equivalent: comparator/ComparatorTest1..5.java, comparator_comparable/_2ComparatorTest.java,
//                  _3ComparableTest.java
//
// Java Comparable.compareTo  <->  C++ operator< or operator<=> (C++20 "spaceship")
// Java Comparator            <->  any callable `bool(const T&, const T&)` passed to std::sort
// Java thenComparing         <->  std::tie(...) < std::tie(...) for lexicographic order

#include <algorithm>
#include <array>
#include <compare>
#include <cstdint>
#include <cstdio>
#include <tuple>

#include "emb/check.hpp"

struct Student {
    const char* name;
    uint8_t roll;
    uint8_t marks;
    uint8_t age;

    // Natural ordering = by roll number (Java: implements Comparable<Student>).
    // `= default` would compare all fields in order; we define it by roll only.
    std::strong_ordering operator<=>(const Student& other) const { return roll <=> other.roll; }
    bool operator==(const Student& other) const { return roll == other.roll; }
};

// Java: Comparator.comparing(Student::getMarks).reversed().thenComparing(Student::getAge)
constexpr auto by_marks_desc_then_age = [](const Student& a, const Student& b) {
    // TODO: marks descending, then age ascending — use std::tie with a/b swapped for marks
};

// Generic "comparing(key)" helper like Java's Comparator.comparing.
template <typename KeyFn>
constexpr auto comparing(KeyFn key) {
    return [key](const auto& a, const auto& b) { return key(a) < key(b); };
}

int main() {
    std::array<Student, 5> s{{
        {"Asha", 4, 88, 20},
        {"Ravi", 2, 95, 21},
        {"Meera", 5, 88, 19},
        {"Kiran", 1, 70, 22},
        {"Dev", 3, 95, 20},
    }};

    // 1. Natural order (Comparable)
    std::sort(s.begin(), s.end());
    EMB_CHECK(s[0].roll == 1 && s[4].roll == 5);

    // 2. Custom comparator with thenComparing semantics
    std::sort(s.begin(), s.end(), by_marks_desc_then_age);
    std::printf("by marks desc, age asc:\n");
    for (const auto& st : s) {
        std::printf("  %-6s marks=%u age=%u\n", st.name, st.marks, st.age);
    }
    EMB_CHECK(s[0].marks == 95 && s[0].age == 20);   // Dev
    EMB_CHECK(s[1].marks == 95 && s[1].age == 21);   // Ravi
    EMB_CHECK(s[2].age == 19);                        // Meera before Asha

    // 3. comparing(key) helper — sort by age
    std::stable_sort(s.begin(), s.end(), comparing([](const Student& x) { return x.age; }));
    EMB_CHECK(s[0].age == 19 && s[4].age == 22);

    // 4. min/max with a comparator (Java: Collections.max(list, cmp))
    const auto oldest = std::max_element(s.begin(), s.end(),
                                         comparing([](const Student& x) { return x.age; }));
    EMB_CHECK(oldest->roll == 1);

    // 5. Sorting int pairs like ComparatorTest1 (int[] intervals by start)
    std::array<std::array<int, 2>, 4> intervals{{{5, 7}, {1, 3}, {2, 6}, {1, 2}}};
    std::sort(intervals.begin(), intervals.end());   // std::array has lexicographic operator<
    EMB_CHECK(intervals[0][0] == 1 && intervals[0][1] == 2);
    EMB_CHECK(intervals[3][0] == 5);

    // Spaceship result can be inspected like Java's compareTo int
    EMB_CHECK((Student{"a", 1, 0, 0} <=> Student{"b", 2, 0, 0}) < 0);

    return emb::report("05_callables/_3_comparators");
}
