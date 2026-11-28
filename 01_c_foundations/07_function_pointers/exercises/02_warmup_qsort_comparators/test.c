#include <stdlib.h>

#include "api.h"
#include "emb_test.h"

TEST(i32_comparator_handles_extremes) {
    int32_t a = INT32_MAX, b = -1, c = INT32_MIN, d = 1;
    CHECK(cmp_i32_asc(&a, &b) > 0);
    CHECK(cmp_i32_asc(&b, &a) < 0);
    CHECK(cmp_i32_asc(&c, &d) < 0);
    CHECK(cmp_i32_asc(&a, &a) == 0);
    int32_t v[] = {5, INT32_MIN, 0, INT32_MAX, -7, INT32_MAX, 1};
    qsort(v, 7, sizeof v[0], cmp_i32_asc);
    const int32_t want[] = {INT32_MIN, -7, 0, 1, 5, INT32_MAX, INT32_MAX};
    CHECK_MEM(v, want, sizeof want);
}

TEST(sort_tasks_by_priority_then_id) {
    task_info_t t[] = {
        {4, 1, "log"}, {2, 5, "ctrl"}, {9, 3, "nav"}, {1, 5, "imu"}, {7, INT32_MIN, "idle"},
    };
    qsort(t, 5, sizeof t[0], cmp_task_by_priority_desc);
    CHECK_STR(t[0].name, "imu"); /* priority 5, id 1 */
    CHECK_STR(t[1].name, "ctrl");
    CHECK_STR(t[2].name, "nav");
    CHECK_STR(t[3].name, "log");
    CHECK_STR(t[4].name, "idle");
}

TEST(bsearch_by_id) {
    task_info_t t[] = {{9, 3, "nav"}, {1, 5, "imu"}, {4, 1, "log"}, {65535, 0, "max"}};
    qsort(t, 4, sizeof t[0], cmp_task_by_id);
    const task_info_t *hit = find_task(t, 4, 4);
    REQUIRE(hit != NULL);
    CHECK_STR(hit->name, "log");
    hit = find_task(t, 4, 65535);
    REQUIRE(hit != NULL);
    CHECK_STR(hit->name, "max");
    CHECK(find_task(t, 4, 2) == NULL);
    CHECK(find_task(t, 0, 4) == NULL);
}
