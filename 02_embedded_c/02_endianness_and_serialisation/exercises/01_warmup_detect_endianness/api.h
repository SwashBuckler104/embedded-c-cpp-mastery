#ifndef DETECT_ENDIAN_API_H
#define DETECT_ENDIAN_API_H
#include <stdbool.h>
#include <stdint.h>
bool is_little_endian(void);
uint8_t byte_in_memory(uint32_t v, unsigned i);
#endif
