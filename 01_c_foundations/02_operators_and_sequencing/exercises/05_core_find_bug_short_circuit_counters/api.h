#ifndef RX_VALIDATE_API_H
#define RX_VALIDATE_API_H
#include <stdbool.h>
#include <stdint.h>
typedef struct {
    uint32_t frames, bad_id, bad_dlc, bad_crc;
} rx_stats_t;
typedef struct {
    uint16_t id;
    uint8_t dlc;
    uint8_t data[8];
    uint8_t crc;
} can_frame_t;
bool rx_validate(const can_frame_t *f, rx_stats_t *s);
uint8_t frame_crc(const can_frame_t *f); /* XOR of id bytes, dlc and data[0..dlc) */
#endif
