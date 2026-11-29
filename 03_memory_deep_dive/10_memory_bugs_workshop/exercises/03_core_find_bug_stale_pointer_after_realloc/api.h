#ifndef STALE_PTR_API_H
#define STALE_PTR_API_H
#include <stdbool.h>
#include <stddef.h>

typedef struct {
    char *data;
    size_t len, cap;
} textbuf_t;

bool tb_init(textbuf_t *tb);
bool tb_append(textbuf_t *tb, const char *s);
void tb_free(textbuf_t *tb);

void *buf_realloc(void *p, size_t n);
void buf_free(void *p);
#endif
