#include <string.h>

#include "api.h"

void reasm_init(reasm_t *r, uint8_t *buf, size_t cap) {
    *r = (reasm_t){.buf = buf, .cap = cap};
}

bool reasm_start(reasm_t *r, size_t total_len) {
    r->expected = total_len;
    r->len = 0;
    r->active = true;
    return true;
}

bool reasm_add(reasm_t *r, const uint8_t *chunk, size_t n) {
    if (!r->active || r->len + n > r->expected) {
        return false;
    }
    memcpy(r->buf + r->len, chunk, n);
    r->len += n;
    return true;
}

bool reasm_complete(const reasm_t *r) { return r->active && r->len == r->expected; }
