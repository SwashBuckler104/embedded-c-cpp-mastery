#ifndef FLAG_MACROS_API_H
#define FLAG_MACROS_API_H
#include <stdbool.h>
#include <stdint.h>
#define FAULT_UNDERVOLT 0
#define FAULT_OVERCURR 7
#define FAULT_OVERTEMP 30
#define FAULT_WATCHDOG 31
uint32_t fault_raise(uint32_t status, unsigned fault);
uint32_t fault_clear(uint32_t status, unsigned fault);
bool fault_active(uint32_t status, unsigned fault);
uint8_t fault_summary(uint32_t status, uint8_t ignore_mask);
#endif
