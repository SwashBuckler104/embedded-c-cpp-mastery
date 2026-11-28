#ifndef BITBAND_API_H
#define BITBAND_API_H
#include <stdbool.h>
#include <stdint.h>
bool bitband_alias(uint32_t word_addr, unsigned bit, uint32_t *alias);
bool bitband_target(uint32_t alias, uint32_t *word_addr, unsigned *bit);
#endif
