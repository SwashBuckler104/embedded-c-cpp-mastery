/*
 * Solution 04 - Find the bug: the rollback that doesn't roll back
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define PARAMS_MAX_AXES 4u

typedef struct {
    float kp, ki, kd;
} pid_gains_t;
typedef struct {
    uint32_t version;
    size_t n_axes;
    pid_gains_t *axes;
} pid_config_t;

typedef struct {
    pid_config_t active;
    pid_config_t backup;
    pid_gains_t backup_axes[PARAMS_MAX_AXES];
} param_service_t;

/* ===================== SOLUTION ===================== */

void params_init(param_service_t *ps, pid_gains_t *table, size_t n_axes) {
    ps->active = (pid_config_t){.version = 1, .n_axes = n_axes, .axes = table};
    ps->backup = (pid_config_t){.version = 1, .n_axes = n_axes, .axes = ps->backup_axes};
}

bool params_update(param_service_t *ps, size_t axis, pid_gains_t g,
                   bool (*validate)(const pid_config_t *cfg)) {
    if (axis >= ps->active.n_axes || ps->active.n_axes > PARAMS_MAX_AXES) {
        return false;
    }
    /* Bug was: ps->backup = ps->active copied the axes POINTER, so the backup
     * shared the table being modified. Deep-copy the table instead. */
    size_t bytes = ps->active.n_axes * sizeof ps->active.axes[0];
    memcpy(ps->backup_axes, ps->active.axes, bytes);
    ps->backup.version = ps->active.version;
    ps->backup.n_axes = ps->active.n_axes;
    ps->backup.axes = ps->backup_axes;

    ps->active.axes[axis] = g;
    ps->active.version++;
    if (!validate(&ps->active)) {
        memcpy(ps->active.axes, ps->backup_axes, bytes); /* restore the contents */
        ps->active.version = ps->backup.version;          /* active.axes is unchanged */
        return false;
    }
    return true;
}

/* ============ CHECKS (same as exercise.c) ============ */

static int failures = 0;

static int check(int ok, int line) {
    if (!ok) {
        printf("      line %d: check failed\n", line);
        failures++;
    }
    return ok;
}

static int check_eq(uintmax_t got, uintmax_t want, int line) {
    if (got != want) {
        printf("      line %d: got %jd, expected %jd\n", line, (intmax_t)got, (intmax_t)want);
        failures++;
        return 0;
    }
    return 1;
}

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

static bool gains_ok(const pid_config_t *cfg) {
    for (size_t i = 0; i < cfg->n_axes; i++) {
        if (cfg->axes[i].kp < 0.0f || cfg->axes[i].ki < 0.0f || cfg->axes[i].kd < 0.0f) {
            return false;
        }
    }
    return true;
}

static void test_valid_update_applies(void) {
    pid_gains_t table[3] = {{4.0f, 0.1f, 0.02f}, {4.0f, 0.1f, 0.02f}, {2.0f, 0.0f, 0.0f}};
    param_service_t ps;
    params_init(&ps, table, 3);
    check(params_update(&ps, 0, (pid_gains_t){4.5f, 0.1f, 0.03f}, gains_ok), __LINE__);
    check_eq((uintmax_t)ps.active.version, 2, __LINE__);
    check(table[0].kp == 4.5f, __LINE__);
}

static void test_rejected_update_restores_gains(void) {
    pid_gains_t table[3] = {{4.0f, 0.1f, 0.02f}, {4.0f, 0.1f, 0.02f}, {2.0f, 0.0f, 0.0f}};
    param_service_t ps;
    params_init(&ps, table, 3);
    check(params_update(&ps, 1, (pid_gains_t){3.0f, 0.1f, 0.02f}, gains_ok), __LINE__);
    check(!params_update(&ps, 0, (pid_gains_t){-4.0f, 0.1f, 0.02f}, gains_ok), __LINE__);
    check_eq((uintmax_t)ps.active.version, 2, __LINE__);
    check(table[0].kp == 4.0f, __LINE__); /* the bad gain must be gone */
    check(table[1].kp == 3.0f, __LINE__); /* the earlier good update stays */
    check(ps.active.axes == table, __LINE__);
}

static void test_out_of_range_axis(void) {
    pid_gains_t table[1] = {{1.0f, 0.0f, 0.0f}};
    param_service_t ps;
    params_init(&ps, table, 1);
    check(!params_update(&ps, 1, (pid_gains_t){2.0f, 0.0f, 0.0f}, gains_ok), __LINE__);
    check_eq((uintmax_t)ps.active.version, 1, __LINE__);
}

int main(void) {
    run("valid update applies", test_valid_update_applies);
    run("rejected update restores gains", test_rejected_update_restores_gains);
    run("out of range axis", test_out_of_range_axis);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
