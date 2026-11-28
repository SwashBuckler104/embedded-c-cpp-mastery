#ifndef ALIGN_API_H
#define ALIGN_API_H
#include <stdbool.h>
#include <stdint.h>
uintptr_t align_down(uintptr_t x, uintptr_t align);
uintptr_t align_up(uintptr_t x, uintptr_t align);
bool is_aligned(uintptr_t x, uintptr_t align);
uintptr_t align_padding(uintptr_t x, uintptr_t align);
#endif
