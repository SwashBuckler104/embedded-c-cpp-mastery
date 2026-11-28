#include <stdlib.h>
#include <string.h>

#include "api.h"
#include "emb_test.h"

/* Exact-size heap storage, so ASan catches a write one past the end. */
static char *storage(size_t cap) {
    char *p = malloc(cap);
    if (p == NULL) {
        abort();
    }
    memset(p, 'X', cap);
    return p;
}

TEST(builds_a_log_line) {
    char *mem = storage(64);
    strbuf_t sb;
    sb_init(&sb, mem, 64);
    sb_append(&sb, "t=");
    sb_append_u32(&sb, 4000000000u);
    sb_append(&sb, " id=0x");
    sb_append_hex8(&sb, 0x3A);
    sb_append_char(&sb, ' ');
    sb_append_u32(&sb, 0);
    CHECK_STR(mem, "t=4000000000 id=0x3A 0");
    CHECK_EQ(sb.len, strlen(mem));
    CHECK(!sb.truncated);
    free(mem);
}

TEST(truncates_and_stays_terminated) {
    char *mem = storage(8);
    strbuf_t sb;
    sb_init(&sb, mem, 8);
    sb_append(&sb, "abc");
    sb_append(&sb, "defghij");
    CHECK_STR(mem, "abcdefg");
    CHECK_EQ(sb.len, 7);
    CHECK(sb.truncated);
    sb_append_char(&sb, 'Z'); /* full: nothing more fits, flag stays set */
    sb_append_u32(&sb, 99);
    CHECK_STR(mem, "abcdefg");
    CHECK(sb.truncated);
    free(mem);
}

TEST(partial_number_and_hex) {
    char *mem = storage(6);
    strbuf_t sb;
    sb_init(&sb, mem, 6);
    sb_append(&sb, "n=");
    sb_append_u32(&sb, 123456); /* only "123" fits */
    CHECK_STR(mem, "n=123");
    CHECK(sb.truncated);
    free(mem);

    mem = storage(4);
    sb_init(&sb, mem, 4);
    sb_append(&sb, "ab");
    sb_append_hex8(&sb, 0xFF); /* one of two digits fits */
    CHECK_STR(mem, "abF");
    CHECK(sb.truncated);
    free(mem);
}

TEST(capacity_one_holds_only_the_terminator) {
    char *mem = storage(1);
    strbuf_t sb;
    sb_init(&sb, mem, 1);
    CHECK_STR(mem, "");
    sb_append(&sb, "x");
    CHECK_STR(mem, "");
    CHECK_EQ(sb.len, 0);
    CHECK(sb.truncated);
    free(mem);
}

TEST(appending_empty_is_not_truncation) {
    char *mem = storage(3);
    strbuf_t sb;
    sb_init(&sb, mem, 3);
    sb_append(&sb, "ab");
    sb_append(&sb, "");
    CHECK(!sb.truncated);
    CHECK_STR(mem, "ab");
    free(mem);
}
