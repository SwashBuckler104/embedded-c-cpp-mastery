// WORKSHEET — generated from ../src by tools/gen_worksheets.py.
// Replace every `// TODO:` with your own code, then run:
//   cmake -B build -DBUILD_WORKSHEETS=ON && cmake --build build -- -k && ctest --test-dir build -R worksheet
// Compare with the reference solution in src/ only after you've tried.

// 09_concurrency / _6_semaphores_and_events
// Java equivalent: notes/_5_synchronizers.md (Semaphore, CountDownLatch)
//
// RTOS primitives map almost 1:1 onto C++20 <semaphore> and <latch>:
//   FreeRTOS binary semaphore "give from ISR"  <-> std::binary_semaphore::release()
//   FreeRTOS counting semaphore (pool of N)    <-> std::counting_semaphore<N>
//   "wait until all drivers initialised"       <-> std::latch (Java CountDownLatch)
// The host versions let you practise the patterns; on a device you use the RTOS API.

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <latch>
#include <semaphore>
#include <thread>
#include <vector>

#include "emb/check.hpp"

// ---- 1. ISR -> task signalling with a binary semaphore --------------------
std::binary_semaphore g_button_sem{0};
std::atomic<int> g_handled{0};

void button_task(int expected) {
    for (int i = 0; i < expected; ++i) {
        g_button_sem.acquire();          // task sleeps here, uses no CPU
        g_handled.fetch_add(1);
    }
}

// ---- 2. Limit concurrent users of N identical resources (e.g. 2 DMA channels)
constexpr int kDmaChannels = 2;
std::counting_semaphore<kDmaChannels> g_dma_pool{kDmaChannels};
std::atomic<int> g_in_use{0};
std::atomic<int> g_max_in_use{0};

void dma_transfer() {
    // TODO: acquire a channel, bump g_in_use and record the max, "transfer", decrement, release
}

int main() {
    // 1. Binary semaphore
    std::thread task(button_task, 3);
    for (int press = 0; press < 3; ++press) {
        // ISR side: give the semaphore. Wait until consumed so presses aren't merged.
        while (g_handled.load() != press) { std::this_thread::yield(); }
        g_button_sem.release();
    }
    task.join();
    EMB_CHECK(g_handled.load() == 3);

    // 2. Counting semaphore
    std::vector<std::thread> users;   // host-only convenience; on an MCU these are RTOS tasks
    for (int i = 0; i < 8; ++i) {
        users.emplace_back([] { for (int k = 0; k < 200; ++k) { dma_transfer(); } });
    }
    for (auto& u : users) { u.join(); }
    std::printf("max DMA channels used at once: %d (limit %d)\n", g_max_in_use.load(), kDmaChannels);
    EMB_CHECK(g_max_in_use.load() >= 1 && g_max_in_use.load() <= kDmaChannels);

    // 3. Latch: main waits until all 3 drivers report "init done".
    std::latch init_done{3};
    std::atomic<int> ready{0};
    std::thread wifi([&] { ready.fetch_add(1); init_done.count_down(); });
    std::thread imu([&] { ready.fetch_add(1); init_done.count_down(); });
    std::thread display([&] { ready.fetch_add(1); init_done.count_down(); });
    init_done.wait();
    EMB_CHECK(ready.load() == 3);
    wifi.join();
    imu.join();
    display.join();

    return emb::report("09_concurrency/_6_semaphores_and_events");
}
