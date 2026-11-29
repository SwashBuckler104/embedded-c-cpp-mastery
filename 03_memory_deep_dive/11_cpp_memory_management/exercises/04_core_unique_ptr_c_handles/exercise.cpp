#include "api.hpp"

void SensorCloser::operator()(sensor* s) const noexcept {
    // TODO: give the handle back to the driver
    (void)s;
}

SensorPtr open_sensor(int bus, int addr) { return SensorPtr(sensor_open(bus, addr)); }

bool rig_open(ImuRig& rig, int bus) {
    // TODO: leaks on a partial failure, and is written like C
    sensor* a = sensor_open(bus, 0x18);
    if (a == nullptr) {
        return false;
    }
    sensor* g = sensor_open(bus, 0x68);
    if (g == nullptr) {
        return false;
    }
    sensor* m = sensor_open(bus, 0x1E);
    if (m == nullptr) {
        return false;
    }
    rig.accel.reset(a);
    rig.gyro.reset(g);
    rig.mag.reset(m);
    return true;
}
