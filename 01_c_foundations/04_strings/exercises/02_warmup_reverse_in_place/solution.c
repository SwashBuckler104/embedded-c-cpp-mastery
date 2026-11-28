#include <string.h>

#include "api.h"

void str_reverse(char *s) {
    size_t len = strlen(s);
    if (len < 2) {
        return; /* also avoids forming s - 1 for "" */
    }
    char *lo = s;
    char *hi = s + len - 1;
    while (lo < hi) {
        char tmp = *lo;
        *lo++ = *hi;
        *hi-- = tmp;
    }
}
