#ifndef CAN_PIPE_API_H
#define CAN_PIPE_API_H
#include <stdbool.h>
#include <stdint.h>

#include "FreeRTOS.h"
typedef struct {
    uint32_t id;
    uint8_t len;
    uint8_t data[8];
} can_frame_t;
#define RX_DEPTH 8
void can_rx_init(void);
void can_rx_isr(const can_frame_t *f);
bool can_rx_get(can_frame_t *out, TickType_t timeout);
uint32_t can_rx_overruns(void);
#endif
