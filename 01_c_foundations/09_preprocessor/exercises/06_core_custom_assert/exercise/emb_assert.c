#include "emb_assert.h"

#include <stddef.h>

/* TODO: file-private handler pointer and crash record */

void assert_set_handler(assert_handler_t h) { (void)h; }

void assert_fail(const char *file, int line, const char *expr) {
    (void)file;
    (void)line;
    (void)expr;
}

const assert_record_t *assert_last_failure(void) {
    static const assert_record_t none = {NULL, 0, NULL, 0};
    return &none;
}
