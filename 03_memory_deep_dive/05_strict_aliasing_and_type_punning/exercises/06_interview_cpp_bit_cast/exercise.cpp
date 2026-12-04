/*
 * Exercise 06 - interview (20-30 min) - Implement `bit_cast` in C++ (pre-C++20)
 *
 * In C++, union punning is undefined, and reinterpret_cast<uint32_t&>(f) violates the aliasing
 * rules. C++20 added std::bit_cast. Toolchains stuck on C++17, which includes many embedded
 * ones, need their own. Implement it below:
 *
 *     template <class To, class From>
 *     To my_bit_cast(const From& src) noexcept;
 *
 * REQUIREMENTS
 *   - Compile-time errors (a static_assert or a constraint) when sizeof(To) != sizeof(From), or
 *     when either type isn't trivially copyable.
 *   - To must be default-constructible for the simple version (state that as a requirement).
 *   - Define it with std::memcpy, which compilers turn into a register move.
 *
 * BUILD AND RUN
 *   g++ -std=c++20 -Wall -Wextra -g -fsanitize=address,undefined exercise.cpp -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.cpp.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <bit>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <type_traits>

/* ===================== YOUR CODE ===================== */

// TODO: add the size and trivially-copyable checks, and copy the bits.
template <class To, class From>
To my_bit_cast(const From& src) noexcept {
    (void)src;
    return To{};
}

/* ============ CHECKS (no need to edit below) ============ */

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

/*
 * HINTS (read one at a time)
 *
 * 1. static_assert(sizeof(To) == sizeof(From)); and static_assert(std::is_trivially_copyable_v<To>
 *    && std::is_trivially_copyable_v<From>);.
 *
 * 2. To dst; std::memcpy(&dst, &src, sizeof(To)); return dst;
 *
 * 3. Why can't this version be constexpr? (memcpy isn't usable in constant expressions.
 *    std::bit_cast is constexpr because it's built on the compiler intrinsic __builtin_bit_cast.)
 *
 * FOLLOW-UP QUESTIONS
 *   - Why is reinterpret_cast<const uint32_t&>(f) undefined, but reinterpret_cast<const unsigned
 *     char*>(&f) fine?
 *   - How would you lift the default-constructible requirement? (Use std::aligned_storage or a
 *     raw byte buffer plus placement or implicit-lifetime rules, or just use C++20.)
 */
