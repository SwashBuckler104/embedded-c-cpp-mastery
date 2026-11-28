#include "api.h"

void bus_init(event_bus_t *bus) { bus->count = 0; }

bool bus_subscribe(event_bus_t *bus, uint16_t event, event_handler_t fn, void *ctx) {
    /* TODO */
    (void)bus;
    (void)event;
    (void)fn;
    (void)ctx;
    return false;
}

bool bus_unsubscribe(event_bus_t *bus, uint16_t event, event_handler_t fn, void *ctx) {
    /* TODO */
    (void)bus;
    (void)event;
    (void)fn;
    (void)ctx;
    return false;
}

size_t bus_publish(const event_bus_t *bus, uint16_t event, int32_t value) {
    /* TODO */
    (void)bus;
    (void)event;
    (void)value;
    return 0;
}
