#include <string.h>

#include "api.h"

bool tb_init(textbuf_t *tb) {
    tb->data = buf_realloc(NULL, 16);
    if (tb->data == NULL) {
        return false;
    }
    tb->data[0] = '\0';
    tb->len = 0;
    tb->cap = 16;
    return true;
}

void tb_free(textbuf_t *tb) {
    buf_free(tb->data);
    tb->data = NULL;
    tb->len = tb->cap = 0;
}

bool tb_append(textbuf_t *tb, const char *s) {
    const size_t n = strlen(s);
    char *end = tb->data + tb->len; /* where the new text goes */
    if (tb->len + n + 1u > tb->cap) {
        size_t cap = tb->cap;
        while (tb->len + n + 1u > cap) {
            cap *= 2u;
        }
        char *bigger = buf_realloc(tb->data, cap);
        if (bigger == NULL) {
            return false;
        }
        tb->data = bigger;
        tb->cap = cap;
    }
    memcpy(end, s, n + 1u);
    tb->len += n;
    return true;
}
