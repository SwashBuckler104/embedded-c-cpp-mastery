#ifndef DEBOUNCE_API_H
#define DEBOUNCE_API_H
#include <stdbool.h>
#include <stdint.h>
typedef enum { DB_NONE, DB_PRESSED, DB_RELEASED } db_event_t;
typedef struct {
    bool stable;
    uint8_t count;
    uint8_t threshold;
} debounce_t;
void db_init(debounce_t *d, uint8_t threshold_ms, bool initial);
db_event_t db_update(debounce_t *d, bool raw);
#endif
