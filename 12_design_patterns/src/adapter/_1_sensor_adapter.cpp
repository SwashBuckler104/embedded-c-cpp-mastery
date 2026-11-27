// 12_design_patterns / adapter / _1_sensor_adapter
// Java equivalent: adapter/_1AdapterPatternDemo.java .. _6BankUPIService.java
//
// The Java version adapts two banks' incompatible APIs (Axis, Yes Bank) behind
// ExternalBankExposedAPIHandler so BankUPIService doesn't care which bank it uses.
//
// Embedded version, same idea: two vendors' temperature sensor drivers with
// incompatible APIs, adapted behind ITemperatureSensor so the application
// (a thermostat) can swap sensors without changing a line. Dependency is
// injected through the constructor — dependency inversion, same as the Java demo.

#include <cstdint>
#include <cstdio>

#include "emb/check.hpp"

// ---- Vendor A driver (can't modify): returns raw 12-bit ADC counts ---------
class VendorA_Tmp36 {
public:
    explicit VendorA_Tmp36(uint16_t simulated_raw) : raw_(simulated_raw) {}
    uint16_t sample_adc() const { return raw_; }   // 0..4095 at 3.3 V, 10 mV/C, 500 mV offset
private:
    uint16_t raw_;
};

// ---- Vendor B driver (can't modify): C-style API, Fahrenheit*100, status code
struct VendorB_Device {
    int32_t simulated_f_x100;
};
int vendorb_read_fahrenheit_x100(const VendorB_Device* dev, int32_t* out) {
    if (dev == nullptr || out == nullptr) { return -1; }
    *out = dev->simulated_f_x100;
    return 0;
}

// ---- The target interface our application wants ---------------------------
class ITemperatureSensor {
public:
    virtual ~ITemperatureSensor() = default;
    // Temperature in milli-degrees Celsius. Returns false on read failure.
    virtual bool read_milli_c(int32_t& out) = 0;
};

// ---- Adapters ---------------------------------------------------------------
class Tmp36Adapter final : public ITemperatureSensor {
public:
    explicit Tmp36Adapter(const VendorA_Tmp36& sensor) : sensor_(sensor) {}
    bool read_milli_c(int32_t& out) override {
        // >>> SOLUTION: mV = raw*3300/4095; milliC = (mV - 500) * 100
        const int32_t mv = static_cast<int32_t>(sensor_.sample_adc()) * 3300 / 4095;
        out = (mv - 500) * 100;
        return true;
        // <<< SOLUTION
    }

private:
    const VendorA_Tmp36& sensor_;
};

class VendorBAdapter final : public ITemperatureSensor {
public:
    explicit VendorBAdapter(const VendorB_Device& dev) : dev_(dev) {}
    bool read_milli_c(int32_t& out) override {
        // >>> SOLUTION: call the C API; on success convert F*100 -> milli-C: (F*100 - 3200) * 50 / 9
        int32_t f_x100 = 0;
        if (vendorb_read_fahrenheit_x100(&dev_, &f_x100) != 0) {
            return false;
        }
        out = (f_x100 - 3200) * 50 / 9;
        return true;
        // <<< SOLUTION
    }

private:
    const VendorB_Device& dev_;
};

// ---- Client (like BankUPIService): only knows the interface ----------------
class Thermostat {
public:
    Thermostat(ITemperatureSensor& sensor, int32_t setpoint_milli_c)
        : sensor_(sensor), setpoint_(setpoint_milli_c) {}

    // Returns true if the heater should be on. Fails safe (heater off) on sensor error.
    bool update() {
        int32_t t = 0;
        if (!sensor_.read_milli_c(t)) {
            return false;
        }
        last_ = t;
        return t < setpoint_;
    }
    int32_t last_reading() const { return last_; }

private:
    ITemperatureSensor& sensor_;
    int32_t setpoint_;
    int32_t last_ = 0;
};

int main() {
    // Swap vendors by changing only these two lines — same as the Java demo comment.
    VendorA_Tmp36 tmp36(930);                     // ~24.9 C
    Tmp36Adapter sensor_a(tmp36);
    Thermostat living_room(sensor_a, 21'000);
    EMB_CHECK(!living_room.update());             // 24.9 C > 21 C -> heater off
    EMB_CHECK(living_room.last_reading() == 24'900);

    VendorB_Device vb{6440};                      // 64.40 F = 18.0 C
    VendorBAdapter sensor_b(vb);
    Thermostat bedroom(sensor_b, 21'000);
    EMB_CHECK(bedroom.update());                  // 18 C < 21 C -> heater on
    EMB_CHECK(bedroom.last_reading() == 18'000);

    std::printf("living room %ld mC, bedroom %ld mC\n", static_cast<long>(living_room.last_reading()),
                static_cast<long>(bedroom.last_reading()));
    return emb::report("12_design_patterns/adapter/_1_sensor_adapter");
}
