#ifndef BATT_MON_API_H
#define BATT_MON_API_H
#include <stdint.h>
enum { FAULT_LOW = 1, FAULT_HIGH = 2 };
#define LOW_MV 13200u
#define HIGH_MV 16900u
extern uint32_t g_fault_count;
extern uint32_t g_log_count;
void log_fault(int code);
void battery_check(uint16_t mv);
#endif
