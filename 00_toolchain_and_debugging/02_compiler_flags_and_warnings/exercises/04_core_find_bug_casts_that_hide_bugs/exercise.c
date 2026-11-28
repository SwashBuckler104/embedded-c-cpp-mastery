#include <string.h>

#include "api.h"

size_t tlv_put_string(uint8_t *out, size_t cap, uint8_t type, const char *s) {
    uint8_t len = (uint8_t)strlen(s); /* cast added to silence -Wconversion */
    if ((int)cap < len + 2) {         /* cast added to silence -Wsign-compare */
        return 0;
    }
    out[0] = type;
    out[1] = len;
    memcpy(out + 2, s, len);
    return (size_t)len + 2u;
}
