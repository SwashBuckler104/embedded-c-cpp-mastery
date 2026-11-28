#ifndef FIELD_API_H
#define FIELD_API_H
#include <stdint.h>
uint32_t field_read(uint32_t reg, unsigned offset, unsigned width);
uint32_t field_write(uint32_t reg, unsigned offset, unsigned width, uint32_t value);
#endif
