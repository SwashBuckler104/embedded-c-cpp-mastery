// 09_concurrency / _4_memory_ordering_handoff
// Java equivalent: WaitAndNotify.java (signal that data is ready)
//
// Pattern: a DMA-complete interrupt fills a buffer, then raises a flag. The
// main loop sees the flag and processes the buffer. Without proper ordering
// the CPU/compiler may reorder so main sees the flag BEFORE the data.
//
//   writer: write data ...; flag.store(true, release)   // "everything before is published"
//   reader: if (flag.load(acquire)) read data ...        // "see everything published before"
//
// On a single-core Cortex-M, the compiler is usually the reorderer; on a
// dual-core (RP2040, ESP32, STM32H7) the hardware can reorder too. std::atomic
// with acquire/release handles both.

#include <array>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <thread>

#include "emb/check.hpp"

class DoubleBuffer {
public:
    // Called by the "DMA ISR" when a block is ready.
    void publish(const std::array<uint16_t, 64>& samples) {
        // >>> SOLUTION: copy into data_, then set ready_ with memory_order_release
        data_ = samples;
        ready_.store(true, std::memory_order_release);
        // <<< SOLUTION
    }

    // Called by the main loop. Returns true if a fresh block was consumed.
    bool try_consume(uint32_t& checksum) {
        // >>> SOLUTION: if ready_ (acquire) is set, sum data_, then clear ready_ (release)
        if (!ready_.load(std::memory_order_acquire)) {
            return false;
        }
        uint32_t s = 0;
        for (uint16_t v : data_) {
            s += v;
        }
        checksum = s;
        ready_.store(false, std::memory_order_release);
        return true;
        // <<< SOLUTION
    }

    bool busy() const { return ready_.load(std::memory_order_acquire); }

private:
    std::array<uint16_t, 64> data_{};
    std::atomic<bool> ready_{false};
};

int main() {
    DoubleBuffer buf;
    constexpr int kBlocks = 2000;
    int bad_blocks = 0;

    std::thread dma([&buf] {
        for (int blk = 1; blk <= kBlocks; ++blk) {
            std::array<uint16_t, 64> samples{};
            samples.fill(static_cast<uint16_t>(blk));
            while (buf.busy()) {
                std::this_thread::yield();   // wait for main to finish the previous block
            }
            buf.publish(samples);
        }
    });

    int received = 0;
    while (received < kBlocks) {
        uint32_t checksum = 0;
        if (buf.try_consume(checksum)) {
            ++received;
            if (checksum != static_cast<uint32_t>(received) * 64U) {
                ++bad_blocks;   // would mean we saw the flag before the data
            }
        }
    }
    dma.join();

    std::printf("received %d blocks, %d corrupted\n", received, bad_blocks);
    EMB_CHECK(bad_blocks == 0);

    return emb::report("09_concurrency/_4_memory_ordering_handoff");
}
