#ifndef EMB_ASSERT_H
#define EMB_ASSERT_H

typedef void (*assert_handler_t)(const char *file, int line, const char *expr);

typedef struct {
    const char *file;
    int line;
    const char *expr;
    unsigned count;
} assert_record_t;

void assert_set_handler(assert_handler_t h);
void assert_fail(const char *file, int line, const char *expr);
const assert_record_t *assert_last_failure(void);

/* TODO: report failures; evaluate cond once; single statement */
#define EMB_ASSERT(cond) ((void)(cond))
/* TODO: a real compile-time check */
#define EMB_STATIC_ASSERT(cond, msg) _Static_assert(1, msg)

#endif
