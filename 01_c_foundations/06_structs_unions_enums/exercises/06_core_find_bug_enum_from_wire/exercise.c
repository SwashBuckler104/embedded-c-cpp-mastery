#include "api.h"

static const uint16_t kLimitMa[MODE_COUNT] = {
    [MODE_IDLE] = 0,
    [MODE_TORQUE] = 20000,
    [MODE_VELOCITY] = 15000,
    [MODE_POSITION] = 10000,
};
_Static_assert(sizeof kLimitMa / sizeof kLimitMa[0] == MODE_COUNT, "one limit per mode");

uint16_t current_limit_for(uint8_t wire_mode) {
    drive_mode_t mode = (drive_mode_t)wire_mode;
    return kLimitMa[mode];
}
