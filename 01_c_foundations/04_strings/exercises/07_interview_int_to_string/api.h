#ifndef I32_TO_STR_API_H
#define I32_TO_STR_API_H
#include <stddef.h>
#include <stdint.h>
int i32_to_str(int32_t v, unsigned base, char *buf, size_t size);
#endif
