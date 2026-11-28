#ifndef MODE_LIMIT_API_H
#define MODE_LIMIT_API_H
#include <stdint.h>
typedef enum { MODE_IDLE, MODE_TORQUE, MODE_VELOCITY, MODE_POSITION, MODE_COUNT } drive_mode_t;
uint16_t current_limit_for(uint8_t wire_mode);
#endif
