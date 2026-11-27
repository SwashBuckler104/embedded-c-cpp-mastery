// WORKSHEET — generated from ../src by tools/gen_worksheets.py.
// Replace every `// TODO:` with your own code, then run:
//   cmake -B build -DBUILD_WORKSHEETS=ON && cmake --build build -- -k && ctest --test-dir build -R worksheet
// Compare with the reference solution in src/ only after you've tried.

// 09_concurrency / _2_critical_sections_and_locks
// Java equivalent: _3ThreadWithSyncBlock.java, _4SynchronizationMethodLevelBlockingIssue.java,
//                  _5...Resolution.java
//
// Java `synchronized(lock) { ... }`  <->  C++ `std::lock_guard<std::mutex> g(m);`
// Bare metal (no RTOS)               <->  disable interrupts for a few cycles (RAII guard)
// RTOS (FreeRTOS, Zephyr)            <->  xSemaphoreTake / k_mutex_lock (wrap in RAII)
//
// Same lesson as the Java examples: lock the SMALLEST possible region, and
// use separate locks for unrelated data so they don't block each other.

#include <array>
#include <cstdint>
#include <cstdio>
#include <mutex>
#include <thread>

#include "emb/check.hpp"

// A multi-field structure that must be updated consistently: a torn read
// (half old, half new) would give a nonsense GPS fix.
struct GpsFix {
    int32_t lat_e7;
    int32_t lon_e7;
    uint32_t timestamp;
};

class SharedGps {
public:
    void update(const GpsFix& fix) {
        // TODO: take the lock for just the copy
    }
    GpsFix snapshot() const {
        std::lock_guard<std::mutex> guard(mutex_);
        return fix_;   // copy out, then release — never hold the lock while processing
    }

private:
    mutable std::mutex mutex_;
    GpsFix fix_{0, 0, 0};
};

// Two independent resources -> two locks (Java _5 "resolution" example).
class Telemetry {
public:
    void add_temp(int16_t t) {
        std::lock_guard<std::mutex> g(temp_mutex_);
        temp_sum_ += t;
        ++temp_n_;
    }
    void add_packet() {
        std::lock_guard<std::mutex> g(net_mutex_);   // doesn't wait for temp_mutex_
        ++packets_;
    }
    int32_t temp_sum() const { std::lock_guard<std::mutex> g(temp_mutex_); return temp_sum_; }
    uint32_t packets() const { std::lock_guard<std::mutex> g(net_mutex_); return packets_; }

    // Need both? std::scoped_lock locks multiple mutexes deadlock-free.
    uint32_t total_events() const {
        std::scoped_lock both(temp_mutex_, net_mutex_);
        return temp_n_ + packets_;
    }

private:
    mutable std::mutex temp_mutex_;
    mutable std::mutex net_mutex_;
    int32_t temp_sum_ = 0;
    uint32_t temp_n_ = 0;
    uint32_t packets_ = 0;
};

int main() {
    SharedGps gps;
    bool torn = false;

    std::thread writer([&gps] {
        for (uint32_t i = 1; i <= 50'000; ++i) {
            // lat and lon always written as a matching pair
            gps.update(GpsFix{static_cast<int32_t>(i), -static_cast<int32_t>(i), i});
        }
    });
    std::thread reader([&gps, &torn] {
        for (int i = 0; i < 50'000; ++i) {
            const GpsFix f = gps.snapshot();
            if (f.lat_e7 != -f.lon_e7) {
                torn = true;
            }
        }
    });
    writer.join();
    reader.join();
    EMB_CHECK(!torn);
    EMB_CHECK(gps.snapshot().timestamp == 50'000);

    Telemetry tel;
    std::thread t1([&tel] { for (int i = 0; i < 10'000; ++i) { tel.add_temp(2); } });
    std::thread t2([&tel] { for (int i = 0; i < 10'000; ++i) { tel.add_packet(); } });
    t1.join();
    t2.join();
    EMB_CHECK(tel.temp_sum() == 20'000);
    EMB_CHECK(tel.packets() == 10'000);
    EMB_CHECK(tel.total_events() == 20'000);
    std::printf("gps ok, telemetry events=%u\n", static_cast<unsigned>(tel.total_events()));

    return emb::report("09_concurrency/_2_critical_sections_and_locks");
}
