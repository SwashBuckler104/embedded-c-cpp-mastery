#include <string.h>

#include "api.h"

size_t tlv_put_string(uint8_t *out, size_t cap, uint8_t type, const char *s) {
    /* Bug was: (uint8_t)strlen(s) silently truncated long strings (300 -> 44),
     * and (int)cap turned large capacities negative. Keep size_t until the
     * value is checked, then narrow with a cast that is provably safe. */
    size_t len = strlen(s);
    if (len > 255u || cap < 2u || len > cap - 2u) {
        return 0;
    }
    out[0] = type;
    out[1] = (uint8_t)len; /* safe: len <= 255 checked above */
    memcpy(out + 2, s, len);
    return len + 2u;
}
