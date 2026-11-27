// WORKSHEET — generated from ../src by tools/gen_worksheets.py.
// Replace every `// TODO:` with your own code, then run:
//   cmake -B build -DBUILD_WORKSHEETS=ON && cmake --build build -- -k && ctest --test-dir build -R worksheet
// Compare with the reference solution in src/ only after you've tried.

// 12_design_patterns / observer / _1_static_observer
// Java: a Subject holds a List<Observer> and notifies them.
// Embedded: the list has a FIXED maximum size (no heap), and observers are
// usually registered once at boot. Typical use: a battery monitor notifies
// the display, the logger and the power manager when the level changes.

#include <array>
#include <cstdint>
#include <cstdio>

#include "emb/check.hpp"

class IBatteryObserver {
public:
    virtual ~IBatteryObserver() = default;
    virtual void on_battery_changed(uint8_t percent) = 0;
};

template <std::size_t MaxObservers>
class BatteryMonitor {
public:
    bool subscribe(IBatteryObserver& o) {
        // TODO: append to observers_ if there's room, else return false
    }

    bool unsubscribe(IBatteryObserver& o) {
        for (std::size_t i = 0; i < count_; ++i) {
            if (observers_[i] == &o) {
                observers_[i] = observers_[--count_];   // order doesn't matter
                return true;
            }
        }
        return false;
    }

    // Called by the ADC sampling code. Only notifies on change (debounce noise
    // with a hysteresis of 2% so observers aren't spammed).
    void update_millivolts(uint16_t mv) {
        const uint8_t percent = to_percent(mv);
        const int diff = static_cast<int>(percent) - static_cast<int>(last_);
        if (diff >= 2 || diff <= -2) {
            last_ = percent;
            for (std::size_t i = 0; i < count_; ++i) {
                observers_[i]->on_battery_changed(percent);
            }
        }
    }

private:
    // Li-ion: 3.0 V = 0 %, 4.2 V = 100 % (linear approximation)
    static uint8_t to_percent(uint16_t mv) {
        if (mv <= 3000) { return 0; }
        if (mv >= 4200) { return 100; }
        return static_cast<uint8_t>((mv - 3000U) * 100U / 1200U);
    }

    std::array<IBatteryObserver*, MaxObservers> observers_{};
    std::size_t count_ = 0;
    uint8_t last_ = 255;   // "unknown" so the first reading always notifies
};

class Display : public IBatteryObserver {
public:
    void on_battery_changed(uint8_t p) override {
        shown = p;
        std::printf("  [display] battery %u%%\n", p);
    }
    uint8_t shown = 0;
};

class PowerManager : public IBatteryObserver {
public:
    void on_battery_changed(uint8_t p) override {
        low_power_mode = p < 15;
        ++notifications;
    }
    bool low_power_mode = false;
    int notifications = 0;
};

int main() {
    BatteryMonitor<4> monitor;
    Display display;
    PowerManager pm;
    EMB_CHECK(monitor.subscribe(display));
    EMB_CHECK(monitor.subscribe(pm));

    monitor.update_millivolts(4100);   // 91 %
    EMB_CHECK(display.shown == 91);
    monitor.update_millivolts(4095);   // 91 % again (noise) -> no notification
    EMB_CHECK(pm.notifications == 1);

    monitor.update_millivolts(3150);   // 12 %
    EMB_CHECK(pm.low_power_mode);
    EMB_CHECK(pm.notifications == 2);

    EMB_CHECK(monitor.unsubscribe(display));
    monitor.update_millivolts(3600);   // 50 %
    EMB_CHECK(display.shown == 12);    // no longer notified
    EMB_CHECK(!pm.low_power_mode);

    return emb::report("12_design_patterns/observer/_1_static_observer");
}
