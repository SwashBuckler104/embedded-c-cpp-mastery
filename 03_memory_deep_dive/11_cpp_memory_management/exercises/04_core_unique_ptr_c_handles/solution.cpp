#include <utility>

#include "api.hpp"

// unique_ptr calls the deleter only for a non-null pointer, so no null check is needed here.
void SensorCloser::operator()(sensor* s) const noexcept { sensor_close(s); }

SensorPtr open_sensor(int bus, int addr) { return SensorPtr(sensor_open(bus, addr)); }

bool rig_open(ImuRig& rig, int bus) {
    // Each handle is owned from the moment it exists, so every early return closes what was
    // opened so far, in reverse order, with no cleanup ladder.
    SensorPtr accel = open_sensor(bus, 0x18);
    if (!accel) {
        return false;
    }
    SensorPtr gyro = open_sensor(bus, 0x68);
    if (!gyro) {
        return false;
    }
    SensorPtr mag = open_sensor(bus, 0x1E);
    if (!mag) {
        return false;
    }
    // Commit only when everything succeeded (the strong guarantee). Move assignment closes the
    // rig's previous sensors.
    rig.accel = std::move(accel);
    rig.gyro = std::move(gyro);
    rig.mag = std::move(mag);
    return true;
}
