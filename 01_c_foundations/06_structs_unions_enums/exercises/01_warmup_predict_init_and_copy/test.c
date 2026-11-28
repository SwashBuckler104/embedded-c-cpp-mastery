#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "emb_test.h"

typedef struct {
    uint8_t id;
    uint8_t buf[3];
    char *tag;
    int gains[2];
} cfg_t;

TEST(predict_init_and_copy) {
    char text[] = "abc";
    cfg_t a = {.id = 5, .buf = {1, [2] = 9}, .tag = text};
    cfg_t b = a;
    b.buf[0] = 42;
    b.gains[1] = 7;
    b.tag[0] = 'X';
    cfg_t c = {0};
    cfg_t d = {.gains[1] = 3, .id = 2};

    char out[256];
    size_t n = 0;
#define EMIT(...) n += (size_t)snprintf(out + n, sizeof out - n, __VA_ARGS__)
    EMIT("%d %d %d\n", a.buf[0], a.buf[1], a.buf[2]);
    EMIT("%d %d\n", b.buf[0], a.gains[1]);
    EMIT("%s %s\n", a.tag, b.tag);
    EMIT("%d %d\n", c.id, c.tag == NULL);
    EMIT("%d %d %d\n", d.id, d.gains[0], d.gains[1]);
    EMIT("%d\n", a.tag == b.tag);
#undef EMIT
    REQUIRE(n < sizeof out);
    CHECK_ANSWER_TEXT(out);
}
