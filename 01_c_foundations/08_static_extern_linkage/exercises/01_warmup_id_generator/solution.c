#include "api.h"

/* File scope + static: shared by the functions below, invisible elsewhere. */
static uint32_t s_last_id;

uint32_t next_id(void) {
    s_last_id++;            /* unsigned wrap-around is well defined */
    if (s_last_id == 0u) {  /* 0 is reserved */
        s_last_id = 1u;
    }
    return s_last_id;
}

void reset_ids(void) { s_last_id = 0u; }

void ids_set_last_for_test(uint32_t last) { s_last_id = last; }
