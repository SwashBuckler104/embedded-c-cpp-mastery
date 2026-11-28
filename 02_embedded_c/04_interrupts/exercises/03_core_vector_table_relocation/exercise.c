#include "api.h"

uint32_t vtor_alignment(uint32_t num_vectors) {
    /* TODO */
    (void)num_vectors;
    return 4;
}

vector_t *vector_table_relocate(const vector_t *flash_table, uint32_t num_vectors, void *ram,
                                size_t ram_bytes) {
    /* TODO */
    (void)flash_table;
    (void)num_vectors;
    (void)ram;
    (void)ram_bytes;
    return NULL;
}

bool vector_table_set(vector_t *table, uint32_t num_vectors, int32_t irqn, vector_t handler) {
    /* TODO */
    (void)table;
    (void)num_vectors;
    (void)irqn;
    (void)handler;
    return false;
}
