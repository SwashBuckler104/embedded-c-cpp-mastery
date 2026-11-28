#include "api.h"

uint32_t tag_pack(size_t size, bool alloc) { return (uint32_t)size | (alloc ? 1u : 0u); }

size_t tag_size(uint32_t tag) { return tag & ~(uint32_t)7u; }

bool tag_alloc(uint32_t tag) { return (tag & 1u) != 0u; }
