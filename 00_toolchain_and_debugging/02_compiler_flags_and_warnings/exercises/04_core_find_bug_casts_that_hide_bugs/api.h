#ifndef TLV_API_H
#define TLV_API_H
#include <stddef.h>
#include <stdint.h>
size_t tlv_put_string(uint8_t *out, size_t cap, uint8_t type, const char *s);
#endif
