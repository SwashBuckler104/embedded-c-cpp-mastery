#include <stdint.h>

#include "api.h"

size_t block_size_for(size_t request) {
    if (request == 0u || request > SIZE_MAX - 15u) {
        return 0u;
    }
    const size_t b = (request + 8u + 7u) & ~(size_t)7u;
    return (b < 16u) ? 16u : b;
}

size_t internal_fragmentation(size_t request) {
    const size_t b = block_size_for(request);
    return (b == 0u) ? 0u : b - request;
}
