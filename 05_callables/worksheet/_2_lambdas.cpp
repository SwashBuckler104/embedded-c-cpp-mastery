// WORKSHEET — generated from ../src by tools/gen_worksheets.py.
// Replace every `// TODO:` with your own code, then run:
//   cmake -B build -DBUILD_WORKSHEETS=ON && cmake --build build -- -k && ctest --test-dir build -R worksheet
// Compare with the reference solution in src/ only after you've tried.

// 05_callables / _2_lambdas
// Java equivalent: _1PredicateTest.java, _4FunctionTest.java
//
// C++ lambdas are like Java lambdas, but YOU choose how variables are captured:
//   [ ]      capture nothing  -> converts to a plain function pointer (usable as a C callback!)
//   [x]      copy x
//   [&x]     reference to x   (danger: dangling if the lambda outlives x)
//   [this]   the current object
// Every lambda has a unique type; passing it as a template parameter lets the
// compiler inline it completely — zero overhead.

#include <array>
#include <cstdint>
#include <cstdio>

#include "emb/check.hpp"

// Java Predicate<T>.and()/or()/negate() equivalents as generic lambdas.
constexpr auto pred_and = [](auto p, auto q) { return [=](auto x) { return p(x) && q(x); }; };
constexpr auto pred_not = [](auto p) { return [=](auto x) { return !p(x); }; };

// Java Function.andThen / compose
constexpr auto compose = [](auto f, auto g) {
    // TODO: return a lambda computing g(f(x)) (f first, then g — like andThen)
};

// Taking any callable via template: fully inlined.
template <typename Fn>
void repeat(uint32_t n, Fn&& fn) {
    for (uint32_t i = 0; i < n; ++i) {
        fn(i);
    }
}

// A C API that only accepts a raw function pointer.
using CCallback = int (*)(int);
int call_c_api(CCallback cb, int arg) { return cb(arg); }

int main() {
    // Basic lambda (Java: Predicate<Integer> isEven = x -> x % 2 == 0;)
    auto is_even = [](int x) { return x % 2 == 0; };
    auto is_positive = [](int x) { return x > 0; };
    auto even_and_positive = pred_and(is_even, is_positive);
    EMB_CHECK(even_and_positive(4));
    EMB_CHECK(!even_and_positive(-4));
    EMB_CHECK(pred_not(is_even)(3));

    // Function composition: raw ADC -> millivolts -> degrees C (deci)
    auto adc_to_mv = [](int raw) { return raw * 3300 / 4095; };
    auto mv_to_deci_c = [](int mv) { return mv - 500; };  // TMP36: 10 mV/C + 500 mV offset, so 1 mV = 0.1 C
    auto adc_to_temp = compose(adc_to_mv, mv_to_deci_c);
    std::printf("adc 930 -> %d deci-C\n", adc_to_temp(930));
    EMB_CHECK(adc_to_temp(930) == 249);

    // Capture by value vs by reference
    int threshold = 10;
    auto by_value = [threshold](int x) { return x > threshold; };
    auto by_ref = [&threshold](int x) { return x > threshold; };
    threshold = 100;
    EMB_CHECK(by_value(50));     // still uses 10
    EMB_CHECK(!by_ref(50));      // sees 100

    // Mutable state inside a lambda (a stateful counter)
    auto make_counter = [] { return [count = 0]() mutable { return ++count; }; };
    auto next_id = make_counter();
    next_id();
    EMB_CHECK(next_id() == 2);

    uint32_t sum = 0;
    repeat(5, [&sum](uint32_t i) { sum += i; });
    EMB_CHECK(sum == 10);

    // Capture-less lambda decays to a function pointer -> works with C APIs.
    EMB_CHECK(call_c_api([](int x) { return x * 2; }, 21) == 42);
    // call_c_api([&sum](int x) { return x; }, 1);   // <- won't compile: has captures

    // Size of a lambda = size of its captures (no heap, no hidden object header).
    std::array<uint8_t, 16> buf{};
    auto uses_buf = [&buf] { return buf.size(); };
    std::printf("sizeof(empty lambda)=%zu sizeof([&buf] lambda)=%zu\n",
                sizeof(is_even), sizeof(uses_buf));
    EMB_CHECK(uses_buf() == 16);

    return emb::report("05_callables/_2_lambdas");
}
