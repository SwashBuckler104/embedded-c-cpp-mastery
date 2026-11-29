#include "api.h"

void db_init(debounce_t *d, uint8_t threshold_ms, bool initial) {
    d->stable = initial;
    d->count = 0;
    d->threshold = threshold_ms;
}

db_event_t db_update(debounce_t *d, bool raw) {
    /* TODO: no filtering at all */
    if (raw != d->stable) {
        d->stable = raw;
        return raw ? DB_PRESSED : DB_RELEASED;
    }
    return DB_NONE;
}
