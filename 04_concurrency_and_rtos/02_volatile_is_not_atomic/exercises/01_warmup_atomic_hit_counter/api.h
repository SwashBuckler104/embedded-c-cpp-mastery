#ifndef HIT_COUNTER_API_H
#define HIT_COUNTER_API_H
#include <stdint.h>
void hits_record(void);
uint32_t hits_take(void);
#endif
