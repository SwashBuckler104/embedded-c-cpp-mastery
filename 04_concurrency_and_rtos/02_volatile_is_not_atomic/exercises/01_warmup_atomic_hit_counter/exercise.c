#include "api.h"

static volatile uint32_t s_hits; /* TODO: volatile is not atomic */

void hits_record(void) { s_hits++; }

uint32_t hits_take(void) {
    const uint32_t n = s_hits;
    s_hits = 0; /* TODO: events between these two lines are lost */
    return n;
}
