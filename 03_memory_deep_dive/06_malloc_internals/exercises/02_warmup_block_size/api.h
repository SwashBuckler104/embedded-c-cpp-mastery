#ifndef BLOCK_SIZE_API_H
#define BLOCK_SIZE_API_H
#include <stddef.h>
size_t block_size_for(size_t request);
size_t internal_fragmentation(size_t request);
#endif
