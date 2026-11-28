#ifndef IMU_PACKET_API_H
#define IMU_PACKET_API_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
typedef struct {
    uint16_t seq;
    uint32_t timestamp_us;
    int16_t gyro[3];
    float temp_c;
} imu_packet_t;
#define IMU_WIRE_SIZE 18u
size_t imu_pack(const imu_packet_t *p, uint8_t *out, size_t out_size);
bool imu_unpack(const uint8_t *in, size_t in_size, imu_packet_t *p);
#endif
