#include <stdbool.h>
#include <string.h>

#include "emb_assert.h"
#include "emb_test.h"

EMB_STATIC_ASSERT(sizeof(int) >= 2, "file-scope static assert works");

static int g_line;
static const char *g_expr;
static const char *g_file;
static int g_calls;

static void capture(const char *file, int line, const char *expr) {
    g_file = file;
    g_line = line;
    g_expr = expr;
    g_calls++;
}

static int g_evals;
static int counted(int v) {
    g_evals++;
    return v;
}

static bool ends_with(const char *s, const char *suffix) {
    size_t n = strlen(s), m = strlen(suffix);
    return n >= m && strcmp(s + n - m, suffix) == 0;
}

TEST(reports_text_file_and_line) {
    assert_set_handler(capture);
    g_calls = 0;
    int x = -3;
    int expected_line = __LINE__ + 1;
    EMB_ASSERT(x > 0);
    CHECK_EQ(g_calls, 1);
    REQUIRE(g_expr != NULL);
    CHECK_STR(g_expr, "x > 0");
    CHECK_EQ(g_line, expected_line);
    CHECK(g_file != NULL && ends_with(g_file, "test.c"));
    EMB_ASSERT(x < 0 || x > 100); /* passes: no call */
    CHECK_EQ(g_calls, 1);
    assert_set_handler(NULL);
}

TEST(condition_evaluated_once) {
    assert_set_handler(capture);
    g_calls = 0;
    g_evals = 0;
    EMB_ASSERT(counted(1));
    CHECK_EQ(g_evals, 1);
    EMB_ASSERT(counted(0));
    CHECK_EQ(g_evals, 2);
    CHECK_EQ(g_calls, 1);
    assert_set_handler(NULL);
}

TEST(single_statement_in_if_else) {
    assert_set_handler(capture);
    g_calls = 0;
    int mode = 2;
    if (mode == 1)
        EMB_ASSERT(mode == 1);
    else
        EMB_ASSERT(mode == 1); /* fails */
    CHECK_EQ(g_calls, 1);
    assert_set_handler(NULL);
}

TEST(default_handler_keeps_a_crash_record) {
    assert_set_handler(NULL);
    unsigned before = assert_last_failure()->count;
    int sensor_ok = 0;
    EMB_ASSERT(sensor_ok);
    const assert_record_t *r = assert_last_failure();
    CHECK_EQ(r->count, before + 1);
    REQUIRE(r->expr != NULL);
    CHECK_STR(r->expr, "sensor_ok");
    CHECK(r->line > 0);
}

TEST(block_scope_static_assert) {
    EMB_STATIC_ASSERT(sizeof(char) == 1, "block-scope static assert works");
    CHECK(true);
}
