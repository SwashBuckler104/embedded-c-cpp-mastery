#include "api.h"

void db_init(debounce_t *d, uint8_t threshold_ms, bool initial) {
    d->stable = initial;
    d->count = 0;
    d->threshold = threshold_ms;
}

db_event_t db_update(debounce_t *d, bool raw) {
    if (raw == d->stable) {
        d->count = 0; /* any agreeing sample restarts the count */
        return DB_NONE;
    }
    d->count++;
    if (d->count < d->threshold) {
        return DB_NONE;
    }
    d->stable = raw;
    d->count = 0;
    return raw ? DB_PRESSED : DB_RELEASED;
}
