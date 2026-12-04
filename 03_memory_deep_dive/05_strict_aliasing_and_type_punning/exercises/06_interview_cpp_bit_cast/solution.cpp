/*
 * Solution 06 - Implement `bit_cast` in C++ (pre-C++20)
 *
 * BUILD AND RUN
 *   g++ -std=c++20 -Wall -Wextra -g -fsanitize=address,undefined solution.cpp -o solution && ./solution
 */

#include <bit>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <type_traits>

/* ===================== SOLUTION ===================== */

// Well-defined reinterpretation of an object's bits for C++11..17.
// Requirements: equal sizes, both trivially copyable, To default-constructible.
template <class To, class From>
To my_bit_cast(const From& src) noexcept {
    static_assert(sizeof(To) == sizeof(From), "bit_cast requires equal sizes");
    static_assert(std::is_trivially_copyable_v<From>, "source must be trivially copyable");
    static_assert(std::is_trivially_copyable_v<To>, "destination must be trivially copyable");
    static_assert(std::is_default_constructible_v<To>,
                  "this version needs a default-constructible To");
    To dst;
    std::memcpy(&dst, &src, sizeof(To));
    return dst;
}

/* ============ CHECKS (same as exercise.cpp) ============ */

static int failures = 0;

static int check(int ok, int line) {
    if (!ok) {
        printf("      line %d: check failed\n", line);
        failures++;
    }
    return ok;
}

static int check_eq(uintmax_t got, uintmax_t want, int line) {
    if (got != want) {
        printf("      line %d: got %jd, expected %jd\n", line, (intmax_t)got, (intmax_t)want);
        failures++;
        return 0;
    }
    return 1;
}

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

struct Pair {
    std::uint16_t a;
    std::uint16_t b;
};

static void test_float_and_double(void) {
    check_eq((uintmax_t)(my_bit_cast<std::uint32_t>(1.0f)), 0x3F800000u, __LINE__);
    check_eq((uintmax_t)(my_bit_cast<std::uint64_t>(-2.0)), 0xC000000000000000ull, __LINE__);
    check(my_bit_cast<float>(0x40490FDBu) == 3.14159274f, __LINE__);
}

static void test_matches_std_bit_cast(void) {
    const double vals[] = {0.0, -0.0, 1e300, 5e-324, 123.456};
    for (double v : vals) {
        check_eq((uintmax_t)(my_bit_cast<std::uint64_t>(v)),
                 (uintmax_t)(std::bit_cast<std::uint64_t>(v)), __LINE__);
    }
}

static void test_struct_round_trip(void) {
    const Pair p{0x1234, 0xABCD};
    const auto u = my_bit_cast<std::uint32_t>(p);
    const auto back = my_bit_cast<Pair>(u);
    check_eq((uintmax_t)back.a, 0x1234, __LINE__);
    check_eq((uintmax_t)back.b, 0xABCD, __LINE__);
}

int main(void) {
    run("float and double", test_float_and_double);
    run("matches std bit cast", test_matches_std_bit_cast);
    run("struct round trip", test_struct_round_trip);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
