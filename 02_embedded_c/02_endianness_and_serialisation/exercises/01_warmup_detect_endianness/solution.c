#include "api.h"

bool is_little_endian(void) {
    const uint32_t probe = 0x01020304u;
    const uint8_t *first = (const uint8_t *)&probe; /* character view: allowed */
    return *first == 0x04u;
}

uint8_t byte_in_memory(uint32_t v, unsigned i) {
    const uint8_t *p = (const uint8_t *)&v;
    return p[i];
}
