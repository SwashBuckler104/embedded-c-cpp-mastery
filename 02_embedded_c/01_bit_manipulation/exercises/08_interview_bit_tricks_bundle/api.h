#ifndef BIT_TRICKS_API_H
#define BIT_TRICKS_API_H
#include <stdbool.h>
#include <stdint.h>
bool is_pow2(uint32_t x);
void swap_xor(uint32_t *a, uint32_t *b);
int32_t sign_extend(uint32_t v, unsigned bits);
uint32_t round_up8(uint32_t x);
#endif
