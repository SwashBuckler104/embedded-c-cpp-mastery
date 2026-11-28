#ifndef STRBUF_API_H
#define STRBUF_API_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
typedef struct {
    char *buf;
    size_t cap;
    size_t len;
    bool truncated;
} strbuf_t;
void sb_init(strbuf_t *sb, char *buf, size_t cap);
void sb_append(strbuf_t *sb, const char *s);
void sb_append_char(strbuf_t *sb, char c);
void sb_append_u32(strbuf_t *sb, uint32_t v);
void sb_append_hex8(strbuf_t *sb, uint8_t v);
#endif
