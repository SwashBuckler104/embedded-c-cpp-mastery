/*
 * Solution 06 - Find the bug: the configuration loader that leaks on bad input
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Provided in the CHECKS section: a counting allocator. */
void *mem_alloc(size_t n);
void mem_free(void *p);

typedef struct {
    double lat_deg, lon_deg;
    float alt_m;
} waypoint_t;
typedef struct {
    waypoint_t *items;
    size_t count;
    char *name;
} mission_t;

enum {
    MISSION_OK = 0,
    MISSION_NOMEM = -1,
    MISSION_SYNTAX = -2,
    MISSION_RANGE = -3,
    MISSION_EMPTY = -4
};

/* ===================== SOLUTION ===================== */

static size_t count_lines(const char *text) {
    size_t n = 0;
    for (const char *p = text; *p != '\0'; p++) {
        n += *p == '\n';
    }
    return n + (text[0] != '\0' && text[strlen(text) - 1] != '\n');
}

/* Parse "lat,lon,alt\n"; returns a pointer past the line, or NULL on a syntax error. */
static const char *parse_line(const char *p, waypoint_t *w) {
    char *end;
    w->lat_deg = strtod(p, &end);
    if (end == p || *end != ',') {
        return NULL;
    }
    p = end + 1;
    w->lon_deg = strtod(p, &end);
    if (end == p || *end != ',') {
        return NULL;
    }
    p = end + 1;
    w->alt_m = strtof(p, &end);
    if (end == p || (*end != '\n' && *end != '\0')) {
        return NULL;
    }
    return *end == '\n' ? end + 1 : end;
}

void mission_free(mission_t *m) {
    if (m != NULL) {
        mem_free(m->items);
        mem_free(m->name);
        mem_free(m);
    }
}

int mission_load(const char *name, const char *text, mission_t **out) {
    /* Bug was: every error return after the first allocation leaked whatever
     * had been allocated so far. One exit path frees a partly built mission. */
    int rc = MISSION_NOMEM;
    mission_t *m = mem_alloc(sizeof *m);
    if (m == NULL) {
        return MISSION_NOMEM;
    }
    m->items = NULL;
    m->name = NULL;
    m->name = mem_alloc(strlen(name) + 1);
    if (m->name == NULL) {
        goto fail;
    }
    strcpy(m->name, name);
    m->count = count_lines(text);
    if (m->count == 0) {
        rc = MISSION_EMPTY;
        goto fail;
    }
    m->items = mem_alloc(m->count * sizeof *m->items);
    if (m->items == NULL) {
        goto fail;
    }
    const char *p = text;
    for (size_t i = 0; i < m->count; i++) {
        p = parse_line(p, &m->items[i]);
        if (p == NULL) {
            rc = MISSION_SYNTAX;
            goto fail;
        }
        if (m->items[i].lat_deg < -90.0 || m->items[i].lat_deg > 90.0 ||
            m->items[i].lon_deg < -180.0 || m->items[i].lon_deg > 180.0) {
            rc = MISSION_RANGE;
            goto fail;
        }
    }
    *out = m;
    return MISSION_OK;
fail:
    mission_free(m);
    return rc;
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

static int check_str(const char *got, const char *want, int line) {
    if (got == NULL || want == NULL || strcmp(got, want) != 0) {
        printf("      line %d: got \"%s\", expected \"%s\"\n", line, got ? got : "(null)",
               want ? want : "(null)");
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

static void test_valid_mission_loads_and_frees(void) {
    g_live = 0;
    mission_t *m = NULL;
    if (!check(mission_load("survey", kGood, &m) == MISSION_OK, __LINE__)) return;
    check_eq((uintmax_t)m->count, 3, __LINE__);
    check(m->items[1].alt_m > 500.0f && m->items[1].alt_m < 501.0f, __LINE__);
    check_str(m->name, "survey", __LINE__);
    mission_free(m);
    check_eq((uintmax_t)g_live, 0, __LINE__);
}

static void test_errors_leave_nothing_allocated(void) {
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
        const int rc = mission_load("bad", cases[i].text, &m);
        check_eq((uintmax_t)rc, (uintmax_t)cases[i].rc, __LINE__);
        check_eq((uintmax_t)g_live, 0, __LINE__);
        check(m == NULL, __LINE__);
    }
}

static void test_out_of_memory_at_every_step(void) {
    for (long fail = 0; fail < 3; fail++) {
        g_live = 0;
        g_fail_after = fail;
        mission_t *m = NULL;
        check_eq((uintmax_t)mission_load("oom", kGood, &m), (uintmax_t)MISSION_NOMEM, __LINE__);
        check_eq((uintmax_t)g_live, 0, __LINE__);
        g_fail_after = -1;
    }
}

int main(void) {
    run("valid mission loads and frees", test_valid_mission_loads_and_frees);
    run("errors leave nothing allocated", test_errors_leave_nothing_allocated);
    run("out of memory at every step", test_out_of_memory_at_every_step);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
