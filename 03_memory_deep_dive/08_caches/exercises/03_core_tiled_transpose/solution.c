#include "api.h"

#define TILE 8u /* one 32-byte cache line of int32_t */

void transpose(int32_t *dst, const int32_t *src, size_t n) {
    for (size_t bi = 0; bi < n; bi += TILE) {
        for (size_t bj = 0; bj < n; bj += TILE) {
            for (size_t i = bi; i < bi + TILE; i++) {
                for (size_t j = bj; j < bj + TILE; j++) {
                    mem_write(&dst[j * n + i], mem_read(&src[i * n + j]));
                }
            }
        }
    }
}
