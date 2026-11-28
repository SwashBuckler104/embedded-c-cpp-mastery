# 03 · Core · A static publish/subscribe event bus

**Type:** implement · **Time:** 30 min

Decoupling modules with events: the battery monitor publishes `EVT_BATTERY_LOW`, and the LED
driver, the logger and the flight mode manager each react, without the battery code knowing
they exist. On an MCU the subscriber table is static: no heap, fixed capacity.

```c
#define BUS_MAX_SUBSCRIBERS 8

typedef void (*event_handler_t)(void *ctx, uint16_t event, int32_t value);

typedef struct {
    struct { uint16_t event; event_handler_t fn; void *ctx; } subs[BUS_MAX_SUBSCRIBERS];
    size_t count;
} event_bus_t;

void   bus_init(event_bus_t *bus);
bool   bus_subscribe(event_bus_t *bus, uint16_t event, event_handler_t fn, void *ctx);
bool   bus_unsubscribe(event_bus_t *bus, uint16_t event, event_handler_t fn, void *ctx);
size_t bus_publish(const event_bus_t *bus, uint16_t event, int32_t value); /* returns handlers called */
```

## Rules
- `bus_subscribe` fails (returns false) if the table is full, `fn` is NULL, or the exact same
  `(event, fn, ctx)` triple is already subscribed.
- Handlers for an event are called in subscription order. The same function may be
  subscribed with different contexts, and each one is a separate subscriber.
- `bus_unsubscribe` removes the matching triple and keeps the remaining subscribers in order.
  It returns false if the triple wasn't subscribed.
- `EVT_ANY` (0xFFFF) subscribes to every event.

**Expected complexity:** O(capacity) per operation.

<details><summary>Hint 1</summary>

Store subscribers in a dense array `[0, count)`. Unsubscribe shifts the tail down by one
(`memmove`) to keep the order.
</details>
<details><summary>Hint 2</summary>

In `bus_publish`, match `s->event == event || s->event == EVT_ANY`.
</details>
<details><summary>Hint 3</summary>

Comparing function pointers with `==` is fine, and so is comparing `void *` contexts.
</details>
