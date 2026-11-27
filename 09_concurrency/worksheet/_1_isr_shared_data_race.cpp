// WORKSHEET — generated from ../src by tools/gen_worksheets.py.
// Replace every `// TODO:` with your own code, then run:
//   cmake -B build -DBUILD_WORKSHEETS=ON && cmake --build build -- -k && ctest --test-dir build -R worksheet
// Compare with the reference solution in src/ only after you've tried.

// 09_concurrency / _1_isr_shared_data_race
// Java equivalent: synchronization/_1ThreadWithoutSync.java, _2ThreadWithSyncMethod.java
//
// On a bare-metal MCU there may be no threads at all — but there ARE
// interrupts, and an ISR (interrupt service routine) can fire between any two
// instructions of main(). That's the same data-race problem as Java threads.
//
// On the host we simulate "ISR vs main loop" with two std::threads.
//
// KEY LESSON: `volatile` is NOT a synchronisation tool. It stops the compiler
// caching a value, but `counter++` is still read-modify-write (3 steps) and
// can be torn. Use std::atomic (or disable interrupts around the access).

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <thread>

#include "emb/check.hpp"

constexpr uint32_t kIncrements = 200'000;

volatile uint32_t g_volatile_counter = 0;   // WRONG tool for the job
std::atomic<uint32_t> g_atomic_counter{0};  // right tool

void isr_like_volatile() {
    for (uint32_t i = 0; i < kIncrements; ++i) {
        g_volatile_counter = g_volatile_counter + 1;  // load, add, store — not atomic
    }
}

void isr_like_atomic() {
    for (uint32_t i = 0; i < kIncrements; ++i) {
        // TODO: atomic increment; relaxed is enough for a pure counter
    }
}

int main() {
    {
        std::thread a(isr_like_volatile);
        std::thread b(isr_like_volatile);
        a.join();
        b.join();
    }
    std::printf("volatile counter: %u (expected %u) %s\n", static_cast<unsigned>(g_volatile_counter),
                2 * kIncrements, g_volatile_counter == 2 * kIncrements ? "(got lucky)" : "<- lost updates!");

    {
        std::thread a(isr_like_atomic);
        std::thread b(isr_like_atomic);
        a.join();
        b.join();
    }
    std::printf("atomic counter:   %u\n", static_cast<unsigned>(g_atomic_counter.load()));
    EMB_CHECK(g_atomic_counter.load() == 2 * kIncrements);

    // On Cortex-M0 (ARMv6-M) there are no LDREX/STREX instructions, so
    // std::atomic<uint32_t>::fetch_add is NOT lock-free there — the toolchain
    // falls back to library calls or you must disable IRQs. Always check:
    std::printf("atomic<uint32_t> lock-free on this target: %s\n",
                std::atomic<uint32_t>::is_always_lock_free ? "yes" : "no");
    static_assert(std::atomic<uint32_t>::is_always_lock_free, "host should be lock-free");

    return emb::report("09_concurrency/_1_isr_shared_data_race");
}
