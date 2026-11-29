#include <stdbool.h>

#include "api.h"

typedef struct {
    char *buf;
    size_t cap;
    size_t len; /* characters produced, including any that didn't fit */
} out_t;

static void put(out_t *o, char c) {
    if (o->len + 1u < o->cap) {
        o->buf[o->len] = c;
    }
    o->len++;
}

static void put_str(out_t *o, const char *s) {
    for (; *s != '\0'; s++) {
        put(o, *s);
    }
}

static void put_uint(out_t *o, unsigned v, unsigned base, bool upper, bool negative, bool zero_pad,
                     unsigned width) {
    const char *digits = upper ? "0123456789ABCDEF" : "0123456789abcdef";
    char tmp[12];
    unsigned n = 0;
    do {
        tmp[n++] = digits[v % base];
        v /= base;
    } while (v != 0u);
    const unsigned body = n + (negative ? 1u : 0u);
    const unsigned pad = width > body ? width - body : 0u;
    if (!zero_pad) {
        for (unsigned i = 0; i < pad; i++) {
            put(o, ' ');
        }
    }
    if (negative) {
        put(o, '-');
    }
    if (zero_pad) {
        for (unsigned i = 0; i < pad; i++) {
            put(o, '0');
        }
    }
    while (n > 0u) {
        put(o, tmp[--n]);
    }
}

int mini_vsnprintf(char *buf, size_t cap, const char *fmt, va_list ap) {
    out_t o = {buf, cap, 0};
    for (const char *p = fmt; *p != '\0'; p++) {
        if (*p != '%') {
            put(&o, *p);
            continue;
        }
        const char *start = p++;
        bool zero_pad = false;
        unsigned width = 0;
        if (*p == '0') {
            zero_pad = true;
            p++;
        }
        while (*p >= '0' && *p <= '9' && width < 64u) {
            width = width * 10u + (unsigned)(*p - '0');
            p++;
        }
        switch (*p) {
        case 'd':
        case 'i': {
            const int v = va_arg(ap, int);
            const unsigned mag = v < 0 ? 0u - (unsigned)v : (unsigned)v;
            put_uint(&o, mag, 10, false, v < 0, zero_pad, width);
            break;
        }
        case 'u':
            put_uint(&o, va_arg(ap, unsigned), 10, false, false, zero_pad, width);
            break;
        case 'x':
        case 'X':
            put_uint(&o, va_arg(ap, unsigned), 16, *p == 'X', false, zero_pad, width);
            break;
        case 'c':
            put(&o, (char)va_arg(ap, int)); /* char arrives promoted to int */
            break;
        case 's': {
            const char *s = va_arg(ap, const char *);
            put_str(&o, s != NULL ? s : "(null)");
            break;
        }
        case '%':
            put(&o, '%');
            break;
        default: /* unsupported: copy the sequence literally */
            for (const char *q = start; q < p; q++) {
                put(&o, *q);
            }
            if (*p == '\0') {
                p--; /* let the loop see the terminator */
            } else {
                put(&o, *p);
            }
            break;
        }
    }
    if (cap > 0u) {
        buf[o.len < cap ? o.len : cap - 1u] = '\0';
    }
    return (int)o.len;
}

int mini_snprintf(char *buf, size_t cap, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    const int n = mini_vsnprintf(buf, cap, fmt, ap);
    va_end(ap);
    return n;
}
