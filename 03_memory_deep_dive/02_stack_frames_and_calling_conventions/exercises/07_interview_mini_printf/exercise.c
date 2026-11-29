#include "api.h"

int mini_vsnprintf(char *buf, size_t cap, const char *fmt, va_list ap) {
    /* TODO: this copies the format string and ignores every conversion */
    (void)ap;
    size_t n = 0;
    for (; fmt[n] != '\0'; n++) {
        if (n + 1u < cap) {
            buf[n] = fmt[n];
        }
    }
    if (cap > 0u) {
        buf[n < cap ? n : cap - 1u] = '\0';
    }
    return (int)n;
}

int mini_snprintf(char *buf, size_t cap, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    const int n = mini_vsnprintf(buf, cap, fmt, ap);
    va_end(ap);
    return n;
}
