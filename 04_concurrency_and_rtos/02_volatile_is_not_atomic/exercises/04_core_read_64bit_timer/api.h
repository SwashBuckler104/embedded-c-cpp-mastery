#ifndef TIMER64_API_H
#define TIMER64_API_H
#include <stdint.h>
typedef uint32_t (*reg_read_fn)(void);
uint64_t timer_read64(reg_read_fn read_hi, reg_read_fn read_lo);
#endif
