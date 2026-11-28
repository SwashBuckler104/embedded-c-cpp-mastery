#include <stdlib.h>

#include "api.h"
#include "emb_test.h"

/* Counting allocator: what LeakSanitizer or Valgrind would report at exit. */
static long g_live;
static long g_fail_after = -1; /* fail the Nth allocation from now (0-based), -1 = never */

void *mem_alloc(size_t n) {
    if (g_fail_after == 0) {
        g_fail_after = -1;
        return NULL;
    }
    if (g_fail_after > 0) {
        g_fail_after--;
    }
    void *p = malloc(n);
    if (p != NULL) {
        g_live++;
    }
    return p;
}

void mem_free(void *p) {
    if (p != NULL) {
        g_live--;
        free(p);
    }
}

static const char kGood[] = "47.397742,8.545594,488.0\n47.398,8.546,500.5\n47.399,8.547,510\n";

TEST(valid_mission_loads_and_frees) {
    g_live = 0;
    mission_t *m = NULL;
    REQUIRE(mission_load("survey", kGood, &m) == MISSION_OK);
    CHECK_EQ(m->count, 3);
    CHECK(m->items[1].alt_m > 500.0f && m->items[1].alt_m < 501.0f);
    CHECK_STR(m->name, "survey");
    mission_free(m);
    CHECK_EQ(g_live, 0);
}

TEST(errors_leave_nothing_allocated) {
    const struct {
        const char *text;
        int rc;
    } cases[] = {
        {"", MISSION_EMPTY},
        {"47.3,8.5\n", MISSION_SYNTAX},
        {"47.3,8.5,488\nnot,a,number\n", MISSION_SYNTAX},
        {"95.0,8.5,488\n", MISSION_RANGE},
        {"47.3,8.5,488\n47.3,200.0,488\n", MISSION_RANGE},
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        g_live = 0;
        mission_t *m = NULL;
        CHECK_EQ(mission_load("bad", cases[i].text, &m), cases[i].rc);
        CHECK_EQ(g_live, 0);
        CHECK(m == NULL);
    }
}

TEST(out_of_memory_at_every_step) {
    for (long fail = 0; fail < 3; fail++) {
        g_live = 0;
        g_fail_after = fail;
        mission_t *m = NULL;
        CHECK_EQ(mission_load("oom", kGood, &m), MISSION_NOMEM);
        CHECK_EQ(g_live, 0);
        g_fail_after = -1;
    }
}
