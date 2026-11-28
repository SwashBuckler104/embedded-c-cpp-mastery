#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "api.h"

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
