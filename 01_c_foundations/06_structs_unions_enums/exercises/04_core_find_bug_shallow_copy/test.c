#include "api.h"
#include "emb_test.h"

static bool all_gains_non_negative(const pid_config_t *cfg) {
    for (size_t i = 0; i < cfg->n_axes; i++) {
        if (cfg->axes[i].kp < 0.0f || cfg->axes[i].ki < 0.0f || cfg->axes[i].kd < 0.0f) {
            return false;
        }
    }
    return true;
}

TEST(valid_update_applies) {
    pid_gains_t table[3] = {{4.0f, 0.1f, 0.02f}, {4.0f, 0.1f, 0.02f}, {2.0f, 0.0f, 0.0f}};
    param_service_t ps;
    params_init(&ps, table, 3);
    CHECK(params_update(&ps, 0, (pid_gains_t){4.5f, 0.1f, 0.03f}, all_gains_non_negative));
    CHECK_EQ(ps.active.version, 2);
    CHECK(table[0].kp == 4.5f);
}

TEST(rejected_update_restores_gains) {
    pid_gains_t table[3] = {{4.0f, 0.1f, 0.02f}, {4.0f, 0.1f, 0.02f}, {2.0f, 0.0f, 0.0f}};
    param_service_t ps;
    params_init(&ps, table, 3);
    CHECK(params_update(&ps, 1, (pid_gains_t){3.0f, 0.1f, 0.02f}, all_gains_non_negative));
    CHECK(!params_update(&ps, 0, (pid_gains_t){-4.0f, 0.1f, 0.02f}, all_gains_non_negative));
    CHECK_EQ(ps.active.version, 2);
    CHECK(table[0].kp == 4.0f); /* the bad gain must be gone */
    CHECK(table[1].kp == 3.0f); /* the earlier good update stays */
    CHECK(ps.active.axes == table);
}

TEST(out_of_range_axis) {
    pid_gains_t table[1] = {{1.0f, 0.0f, 0.0f}};
    param_service_t ps;
    params_init(&ps, table, 1);
    CHECK(!params_update(&ps, 1, (pid_gains_t){2.0f, 0.0f, 0.0f}, all_gains_non_negative));
    CHECK_EQ(ps.active.version, 1);
}
