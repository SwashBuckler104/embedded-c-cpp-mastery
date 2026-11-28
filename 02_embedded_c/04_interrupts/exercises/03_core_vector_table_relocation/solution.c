#include <string.h>

#include "api.h"

uint32_t vtor_alignment(uint32_t num_vectors) {
    uint64_t bytes = (uint64_t)num_vectors * sizeof(vector_t);
    uint32_t align = 128u;
    while (align < bytes) {
        align <<= 1;
    }
    return align;
}

vector_t *vector_table_relocate(const vector_t *flash_table, uint32_t num_vectors, void *ram,
                                size_t ram_bytes) {
    uintptr_t align = vtor_alignment(num_vectors);
    size_t table_bytes = (size_t)num_vectors * sizeof(vector_t);
    uintptr_t start = (uintptr_t)ram;
    uintptr_t a = (start + align - 1u) & ~(align - 1u);
    if (a - start > ram_bytes || table_bytes > ram_bytes - (a - start)) {
        return NULL;
    }
    vector_t *table = (vector_t *)a;
    memcpy(table, flash_table, table_bytes);
    return table;
}

bool vector_table_set(vector_t *table, uint32_t num_vectors, int32_t irqn, vector_t handler) {
    int64_t index = (int64_t)irqn + 16;
    if (index < 2 || index >= (int64_t)num_vectors) {
        return false; /* 0 is the stack pointer, 1 is Reset */
    }
    table[index] = handler;
    return true;
}
