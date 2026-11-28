#ifndef EVENT_BUS_API_H
#define EVENT_BUS_API_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define BUS_MAX_SUBSCRIBERS 8u
#define EVT_ANY 0xFFFFu
typedef void (*event_handler_t)(void *ctx, uint16_t event, int32_t value);
typedef struct {
    struct {
        uint16_t event;
        event_handler_t fn;
        void *ctx;
    } subs[BUS_MAX_SUBSCRIBERS];
    size_t count;
} event_bus_t;
void bus_init(event_bus_t *bus);
bool bus_subscribe(event_bus_t *bus, uint16_t event, event_handler_t fn, void *ctx);
bool bus_unsubscribe(event_bus_t *bus, uint16_t event, event_handler_t fn, void *ctx);
size_t bus_publish(const event_bus_t *bus, uint16_t event, int32_t value);
#endif
