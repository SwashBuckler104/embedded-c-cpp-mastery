#include <string.h>

#include "api.h"

void sb_init(strbuf_t *sb, char *buf, size_t cap) {
    sb->buf = buf;
    sb->cap = cap;
    sb->len = 0;
    sb->truncated = false;
    buf[0] = '\0';
}

void sb_append(strbuf_t *sb, const char *s) {
    /* TODO: bounded append with a sticky truncation flag */
    (void)sb;
    (void)s;
}

void sb_append_char(strbuf_t *sb, char c) {
    /* TODO */
    (void)sb;
    (void)c;
}

void sb_append_u32(strbuf_t *sb, uint32_t v) {
    /* TODO */
    (void)sb;
    (void)v;
}

void sb_append_hex8(strbuf_t *sb, uint8_t v) {
    /* TODO */
    (void)sb;
    (void)v;
}
