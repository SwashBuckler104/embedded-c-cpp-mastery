#ifndef REASM_API_H
#define REASM_API_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
typedef struct {
    uint8_t *buf;
    size_t cap;
    size_t len;
    size_t expected;
    bool active;
} reasm_t;
void reasm_init(reasm_t *r, uint8_t *buf, size_t cap);
bool reasm_start(reasm_t *r, size_t total_len);
bool reasm_add(reasm_t *r, const uint8_t *chunk, size_t n);
bool reasm_complete(const reasm_t *r);
#endif
