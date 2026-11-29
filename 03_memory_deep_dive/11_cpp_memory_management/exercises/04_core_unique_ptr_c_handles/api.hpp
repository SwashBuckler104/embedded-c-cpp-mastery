#ifndef SENSOR_HANDLES_HPP
#define SENSOR_HANDLES_HPP
#include <memory>

// ---- a C driver API (provided by the test) ----
struct sensor;                              // opaque
sensor* sensor_open(int bus, int addr);     // nullptr on failure
void sensor_close(sensor* s);               // must be called exactly once per open handle

// ---- your RAII layer ----
struct SensorCloser {
    void operator()(sensor* s) const noexcept;
};
using SensorPtr = std::unique_ptr<sensor, SensorCloser>;

SensorPtr open_sensor(int bus, int addr);   // empty on failure

struct ImuRig {
    SensorPtr accel;  // I2C address 0x18
    SensorPtr gyro;   // I2C address 0x68
    SensorPtr mag;    // I2C address 0x1E
};

// Opens all three sensors on `bus`. All or nothing: on failure, every sensor this call opened is
// closed again and `rig` is left exactly as it was. On success, `rig`'s previous sensors (if any)
// are closed and replaced.
bool rig_open(ImuRig& rig, int bus);
#endif
