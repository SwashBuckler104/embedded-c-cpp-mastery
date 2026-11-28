#include <string.h>

#include "api.h"

void sb_init(strbuf_t *sb, char *buf, size_t cap) {
    sb->buf = buf;
    sb->cap = cap;
    sb->len = 0;
    sb->truncated = false;
    buf[0] = '\0';
}

static void append_n(strbuf_t *sb, const char *s, size_t n) {
    size_t room = sb->cap - 1u - sb->len; /* len <= cap - 1 always holds */
    size_t take = n <= room ? n : room;
    memcpy(sb->buf + sb->len, s, take);
    sb->len += take;
    sb->buf[sb->len] = '\0';
    if (take < n) {
        sb->truncated = true;
    }
}

void sb_append(strbuf_t *sb, const char *s) { append_n(sb, s, strlen(s)); }

void sb_append_char(strbuf_t *sb, char c) { append_n(sb, &c, 1); }

void sb_append_u32(strbuf_t *sb, uint32_t v) {
    char tmp[11]; /* "4294967295" + '\0' */
    char *p = tmp + sizeof tmp;
    *--p = '\0';
    do {
        *--p = (char)('0' + v % 10u);
        v /= 10u;
    } while (v != 0u);
    sb_append(sb, p);
}

void sb_append_hex8(strbuf_t *sb, uint8_t v) {
    static const char digits[] = "0123456789ABCDEF";
    char hex[2] = {digits[v >> 4], digits[v & 0x0Fu]};
    append_n(sb, hex, 2);
}
