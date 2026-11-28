#include <string.h>

#include "api.h"

void bus_init(event_bus_t *bus) { bus->count = 0; }

static size_t find(const event_bus_t *bus, uint16_t event, event_handler_t fn, void *ctx) {
    for (size_t i = 0; i < bus->count; i++) {
        if (bus->subs[i].event == event && bus->subs[i].fn == fn && bus->subs[i].ctx == ctx) {
            return i;
        }
    }
    return bus->count; /* not found */
}

bool bus_subscribe(event_bus_t *bus, uint16_t event, event_handler_t fn, void *ctx) {
    if (fn == NULL || bus->count == BUS_MAX_SUBSCRIBERS ||
        find(bus, event, fn, ctx) != bus->count) {
        return false;
    }
    bus->subs[bus->count].event = event;
    bus->subs[bus->count].fn = fn;
    bus->subs[bus->count].ctx = ctx;
    bus->count++;
    return true;
}

bool bus_unsubscribe(event_bus_t *bus, uint16_t event, event_handler_t fn, void *ctx) {
    size_t i = find(bus, event, fn, ctx);
    if (i == bus->count) {
        return false;
    }
    /* Shift the tail down one slot, keeping subscription order. */
    memmove(&bus->subs[i], &bus->subs[i + 1], (bus->count - i - 1) * sizeof bus->subs[0]);
    bus->count--;
    return true;
}

size_t bus_publish(const event_bus_t *bus, uint16_t event, int32_t value) {
    size_t called = 0;
    for (size_t i = 0; i < bus->count; i++) {
        if (bus->subs[i].event == event || bus->subs[i].event == EVT_ANY) {
            bus->subs[i].fn(bus->subs[i].ctx, event, value);
            called++;
        }
    }
    return called;
}
