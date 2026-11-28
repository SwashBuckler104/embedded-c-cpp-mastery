#ifndef VTOR_API_H
#define VTOR_API_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
typedef void (*vector_t)(void);
uint32_t vtor_alignment(uint32_t num_vectors);
vector_t *vector_table_relocate(const vector_t *flash_table, uint32_t num_vectors, void *ram,
                                size_t ram_bytes);
bool vector_table_set(vector_t *table, uint32_t num_vectors, int32_t irqn, vector_t handler);
#endif
