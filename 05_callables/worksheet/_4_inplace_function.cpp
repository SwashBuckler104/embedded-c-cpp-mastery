// WORKSHEET — generated from ../src by tools/gen_worksheets.py.
// Replace every `// TODO:` with your own code, then run:
//   cmake -B build -DBUILD_WORKSHEETS=ON && cmake --build build -- -k && ctest --test-dir build -R worksheet
// Compare with the reference solution in src/ only after you've tried.

// 05_callables / _4_inplace_function
// Java: any functional interface object.  C++: std::function — BUT std::function
// may heap-allocate when the captured state is large, and needs RTTI for
// target_type(). Embedded codebases use a fixed-buffer alternative
// (etl::delegate, stdext::inplace_function, C++26 std::function_ref).
//
// Here we build a minimal InplaceFunction<R(Args...), BufferSize>:
//   - stores the callable inside an internal buffer (no heap)
//   - capture too big? -> compile error, not a runtime surprise

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <new>
#include <type_traits>
#include <utility>

#include "emb/check.hpp"

template <typename Signature, std::size_t Capacity = 16>
class InplaceFunction;

template <typename R, typename... Args, std::size_t Capacity>
class InplaceFunction<R(Args...), Capacity> {
public:
    InplaceFunction() = default;

    template <typename F, typename = std::enable_if_t<!std::is_same_v<std::decay_t<F>, InplaceFunction>>>
    InplaceFunction(F&& f) {  // NOLINT: implicit like std::function
        using Fn = std::decay_t<F>;
        static_assert(sizeof(Fn) <= Capacity, "callable too big for InplaceFunction buffer");
        static_assert(alignof(Fn) <= alignof(std::max_align_t));
        static_assert(std::is_trivially_copyable_v<Fn> && std::is_trivially_destructible_v<Fn>,
                      "keep it simple: only trivially copyable captures");
        ::new (static_cast<void*>(storage_)) Fn(std::forward<F>(f));
        // TODO: set invoke_ to a captureless lambda that casts storage back to Fn and calls it
    }

    R operator()(Args... args) { return invoke_(storage_, std::forward<Args>(args)...); }
    explicit operator bool() const { return invoke_ != nullptr; }

private:
    alignas(std::max_align_t) std::byte storage_[Capacity]{};
    R (*invoke_)(void*, Args...) = nullptr;
};

// An event system using InplaceFunction — e.g. button press handlers.
class Button {
public:
    using Handler = InplaceFunction<void(uint32_t), 16>;
    void on_press(Handler h) { handler_ = h; }
    void simulate_press(uint32_t timestamp) {
        if (handler_) {
            handler_(timestamp);
        }
    }

private:
    Handler handler_;
};

int main() {
    InplaceFunction<int(int, int)> add = [](int a, int b) { return a + b; };
    EMB_CHECK(add(2, 3) == 5);

    int offset = 100;
    InplaceFunction<int(int)> add_offset = [offset](int x) { return x + offset; };
    EMB_CHECK(add_offset(1) == 101);

    uint32_t presses = 0;
    uint32_t last_ts = 0;
    Button btn;
    btn.on_press([&presses, &last_ts](uint32_t ts) {   // two pointers = 16 bytes on 64-bit host
        ++presses;
        last_ts = ts;
    });
    btn.simulate_press(1000);
    btn.simulate_press(1250);
    EMB_CHECK(presses == 2 && last_ts == 1250);

    // Uncomment to see the compile-time guard trigger:
    // std::array<uint8_t, 64> big{};
    // InplaceFunction<void()> too_big = [big] { (void)big; };

    std::printf("sizeof(InplaceFunction<void(),16>)=%zu, never touches the heap\n",
                sizeof(InplaceFunction<void(), 16>));
    return emb::report("05_callables/_4_inplace_function");
}
