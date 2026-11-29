#include "api.h"
#include "emb_test.h"

TEST(fixed_priority_matches_the_lesson_timeline) {
    const task_t set[] = {{'A', 1, 4}, {'B', 2, 6}, {'C', 3, 12}};
    char tl[13];
    const sim_result_t r = simulate(set, 3, SCHED_FIXED_PRIORITY, 12, tl);
    CHECK_STR(tl, "ABBCACBBAC..");
    CHECK_EQ(r.misses, 0u);
    CHECK_EQ(r.worst[2], 10u);
    CHECK_EQ(r.preemptions, 2u); /* C at t=4 and t=6 */
}

TEST(full_utilisation_fixed_priority_misses_edf_does_not) {
    const task_t set[] = {{'A', 2, 4}, {'B', 3, 6}}; /* U = 0.5 + 0.5 = 1.0 */
    char tl[13];
    const sim_result_t fp = simulate(set, 2, SCHED_FIXED_PRIORITY, 12, tl);
    CHECK(fp.misses >= 1u);
    const sim_result_t edf = simulate(set, 2, SCHED_EDF, 12, tl);
    CHECK_EQ(edf.misses, 0u);
    CHECK_STR(tl, "AABBBAABAABB");
    CHECK_EQ(edf.worst[1], 6u);
}

TEST(edf_ties_go_to_the_lower_index) {
    const task_t set[] = {{'X', 1, 2}, {'Y', 1, 2}};
    char tl[5];
    const sim_result_t r = simulate(set, 2, SCHED_EDF, 4, tl);
    CHECK_STR(tl, "XYXY");
    CHECK_EQ(r.misses, 0u);
    CHECK_EQ(r.preemptions, 0u);
}

TEST(overload_misses_under_both) {
    const task_t set[] = {{'A', 3, 4}, {'B', 2, 5}}; /* U = 1.15 */
    const sim_result_t fp = simulate(set, 2, SCHED_FIXED_PRIORITY, 20, NULL);
    const sim_result_t edf = simulate(set, 2, SCHED_EDF, 20, NULL);
    CHECK(fp.misses > 0u);
    CHECK(edf.misses > 0u);
}

TEST(idle_ticks) {
    const task_t set[] = {{'S', 1, 5}};
    char tl[11];
    const sim_result_t r = simulate(set, 1, SCHED_EDF, 10, tl);
    CHECK_STR(tl, "S....S....");
    CHECK_EQ(r.worst[0], 1u);
}
