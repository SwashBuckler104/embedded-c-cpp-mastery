#include <string.h>

#include "api.h"
#include "emb_test.h"

enum { EVT_BATTERY_LOW = 1, EVT_GPS_LOST = 2 };

typedef struct {
    char log[64];
    int32_t last_value;
    int calls;
} recorder_t;

static void record(void *ctx, uint16_t event, int32_t value) {
    recorder_t *r = ctx;
    size_t n = strlen(r->log);
    if (n + 2 < sizeof r->log) {
        r->log[n] = (char)('0' + event);
        r->log[n + 1] = '\0';
    }
    r->last_value = value;
    r->calls++;
}

static void tag_a(void *ctx, uint16_t event, int32_t value) {
    (void)event;
    (void)value;
    strcat(ctx, "A");
}
static void tag_b(void *ctx, uint16_t event, int32_t value) {
    (void)event;
    (void)value;
    strcat(ctx, "B");
}

TEST(publish_reaches_matching_subscribers_with_their_context) {
    event_bus_t bus;
    bus_init(&bus);
    recorder_t led = {0}, logger = {0};
    CHECK(bus_subscribe(&bus, EVT_BATTERY_LOW, record, &led));
    CHECK(bus_subscribe(&bus, EVT_BATTERY_LOW, record, &logger)); /* same fn, other ctx */
    CHECK_EQ(bus_publish(&bus, EVT_BATTERY_LOW, 13900), 2);
    CHECK_EQ(led.last_value, 13900);
    CHECK_EQ(logger.calls, 1);
    CHECK_EQ(bus_publish(&bus, EVT_GPS_LOST, 0), 0);
    CHECK_EQ(led.calls, 1);
}

TEST(order_and_wildcard) {
    event_bus_t bus;
    bus_init(&bus);
    char trace[16] = "";
    CHECK(bus_subscribe(&bus, EVT_GPS_LOST, tag_a, trace));
    CHECK(bus_subscribe(&bus, EVT_ANY, tag_b, trace));
    CHECK_EQ(bus_publish(&bus, EVT_GPS_LOST, 0), 2);
    CHECK_STR(trace, "AB");
    CHECK_EQ(bus_publish(&bus, EVT_BATTERY_LOW, 0), 1);
    CHECK_STR(trace, "ABB");
}

TEST(rejects_duplicates_null_and_overflow) {
    event_bus_t bus;
    bus_init(&bus);
    recorder_t r[BUS_MAX_SUBSCRIBERS + 1];
    memset(r, 0, sizeof r);
    CHECK(!bus_subscribe(&bus, 1, NULL, &r[0]));
    CHECK(bus_subscribe(&bus, 1, record, &r[0]));
    CHECK(!bus_subscribe(&bus, 1, record, &r[0]));
    for (size_t i = 1; i < BUS_MAX_SUBSCRIBERS; i++) {
        CHECK(bus_subscribe(&bus, 1, record, &r[i]));
    }
    CHECK(!bus_subscribe(&bus, 1, record, &r[BUS_MAX_SUBSCRIBERS]));
    CHECK_EQ(bus.count, BUS_MAX_SUBSCRIBERS);
}

TEST(unsubscribe_keeps_order) {
    event_bus_t bus;
    bus_init(&bus);
    char trace[16] = "";
    char other[16] = "";
    CHECK(bus_subscribe(&bus, 1, tag_a, trace));
    CHECK(bus_subscribe(&bus, 1, tag_b, other));
    CHECK(bus_subscribe(&bus, 1, tag_b, trace));
    CHECK(bus_unsubscribe(&bus, 1, tag_b, other));
    CHECK(!bus_unsubscribe(&bus, 1, tag_b, other));
    CHECK(!bus_unsubscribe(&bus, 2, tag_a, trace)); /* wrong event */
    CHECK_EQ(bus_publish(&bus, 1, 0), 2);
    CHECK_STR(trace, "AB");
    CHECK_STR(other, "");
}
