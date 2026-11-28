#ifndef CHECKED_ADD_API_H
#define CHECKED_ADD_API_H
#include <stdbool.h>
#include <stdint.h>
bool add_i32_checked(int32_t a, int32_t b, int32_t *out);
bool sub_i32_checked(int32_t a, int32_t b, int32_t *out);
#endif
