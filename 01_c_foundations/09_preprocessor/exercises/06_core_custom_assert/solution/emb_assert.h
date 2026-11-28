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

/* One statement (do/while(0)), cond evaluated once, text captured with #cond,
 * file and line taken at the point of use. */
#define EMB_ASSERT(cond)                                  \
    do {                                                  \
        if (!(cond)) {                                    \
            assert_fail(__FILE__, __LINE__, #cond);       \
        }                                                 \
    } while (0)

#define EMB_STATIC_ASSERT(cond, msg) _Static_assert(cond, msg)

#endif
