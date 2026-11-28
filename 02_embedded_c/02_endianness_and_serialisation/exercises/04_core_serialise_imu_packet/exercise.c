#include "api.h"

size_t imu_pack(const imu_packet_t *p, uint8_t *out, size_t out_size) {
    (void)p;
    (void)out;
    (void)out_size;
    return 0; /* TODO */
}

bool imu_unpack(const uint8_t *in, size_t in_size, imu_packet_t *p) {
    (void)in;
    (void)in_size;
    (void)p;
    return false; /* TODO */
}
