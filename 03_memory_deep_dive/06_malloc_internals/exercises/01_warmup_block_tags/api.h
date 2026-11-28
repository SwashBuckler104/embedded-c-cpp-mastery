#ifndef BLOCK_TAGS_API_H
#define BLOCK_TAGS_API_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
uint32_t tag_pack(size_t size, bool alloc);
size_t tag_size(uint32_t tag);
bool tag_alloc(uint32_t tag);
#endif
