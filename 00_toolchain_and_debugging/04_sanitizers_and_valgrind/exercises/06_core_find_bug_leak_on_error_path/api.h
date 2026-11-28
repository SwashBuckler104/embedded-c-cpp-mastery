#ifndef MISSION_API_H
#define MISSION_API_H
#include <stddef.h>
/* Provided by the test: a counting allocator. */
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

enum { MISSION_OK = 0, MISSION_NOMEM = -1, MISSION_SYNTAX = -2, MISSION_RANGE = -3, MISSION_EMPTY = -4 };
int mission_load(const char *name, const char *text, mission_t **out);
void mission_free(mission_t *m);
#endif
