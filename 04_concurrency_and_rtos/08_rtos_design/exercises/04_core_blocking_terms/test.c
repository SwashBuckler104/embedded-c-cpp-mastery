#include "api.h"
#include "emb_test.h"

/* Four tasks (0 highest), three resources:
 *   R0 SPI bus     used by tasks 0 (40 us) and 2 (100 us) and 3 (60 us)
 *   R1 log buffer  used by tasks 1 (30 us) and 3 (200 us)
 *   R2 config      used by tasks 2 (50 us) and 3 (80 us)          */
static const crit_section_t kCs[] = {
    {0, 0, 40}, {2, 0, 100}, {3, 0, 60}, {1, 1, 30}, {3, 1, 200}, {2, 2, 50}, {3, 2, 80},
};
enum { N_CS = sizeof kCs / sizeof kCs[0], N_TASKS = 4, N_RES = 4 };

TEST(ceilings) {
    uint8_t c[N_RES];
    resource_ceilings(kCs, N_CS, N_RES, c);
    CHECK_EQ(c[0], 0u);
    CHECK_EQ(c[1], 1u);
    CHECK_EQ(c[2], 2u);
    CHECK_EQ(c[3], NO_CEILING); /* unused resource */
}

TEST(priority_ceiling_blocks_at_most_once) {
    uint32_t b[N_TASKS];
    pcp_blocking(kCs, N_CS, N_TASKS, N_RES, b);
    CHECK_EQ(b[0], 100u); /* task 2's SPI section */
    CHECK_EQ(b[1], 200u); /* task 3's log section, or SPI via the ceiling: max is 200 */
    CHECK_EQ(b[2], 200u); /* task 3: log (ceiling 1 <= 2), config, SPI */
    CHECK_EQ(b[3], 0u);   /* nothing below the lowest task */
}

TEST(priority_inheritance_can_chain) {
    uint32_t b[N_TASKS];
    pip_blocking(kCs, N_CS, N_TASKS, N_RES, b);
    /* task 0: can be blocked once by task 2 (SPI 100) and once by task 3 (SPI 60) = 160,
     * and by resource: only SPI has ceiling 0, longest lower section 100. min = 100. */
    CHECK_EQ(b[0], 100u);
    /* task 1: by task: task 2 max(SPI 100) + task 3 max(SPI 60, log 200) = 300;
     * by resource: SPI 100 + log 200 = 300. */
    CHECK_EQ(b[1], 300u);
    /* task 2: only task 3 is lower: its longest section on R0, R1 or R2 is 200. By resource:
     * 60 + 200 + 80 = 340. min = 200. */
    CHECK_EQ(b[2], 200u);
    CHECK_EQ(b[3], 0u);
}

TEST(no_shared_resources_no_blocking) {
    const crit_section_t own[] = {{0, 0, 10}, {1, 1, 20}, {2, 2, 30}};
    uint32_t b[3];
    pcp_blocking(own, 3, 3, 3, b);
    CHECK_EQ(b[0] + b[1] + b[2], 0u);
    pip_blocking(own, 3, 3, 3, b);
    CHECK_EQ(b[0] + b[1] + b[2], 0u);
}
