#include "emb_assert.h"

#include <stddef.h>

static assert_record_t s_record; /* would live in a no-init RAM section on target */

static void default_handler(const char *file, int line, const char *expr) {
    s_record.file = file;
    s_record.line = line;
    s_record.expr = expr;
    s_record.count++;
    /* on target: NVIC_SystemReset(); */
}

static assert_handler_t s_handler = default_handler;

void assert_set_handler(assert_handler_t h) { s_handler = h != NULL ? h : default_handler; }

void assert_fail(const char *file, int line, const char *expr) { s_handler(file, line, expr); }

const assert_record_t *assert_last_failure(void) { return &s_record; }
