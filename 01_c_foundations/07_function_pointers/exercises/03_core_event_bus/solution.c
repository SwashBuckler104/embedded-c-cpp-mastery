/*
 * Solution 03 - A static publish/subscribe event bus
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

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

/* ===================== SOLUTION ===================== */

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

/* ============ CHECKS (same as exercise.c) ============ */

static int failures = 0;

static int check(int ok, int line) {
    if (!ok) {
        printf("      line %d: check failed\n", line);
        failures++;
    }
    return ok;
}

static int check_eq(uintmax_t got, uintmax_t want, int line) {
    if (got != want) {
        printf("      line %d: got %jd, expected %jd\n", line, (intmax_t)got, (intmax_t)want);
        failures++;
        return 0;
    }
    return 1;
}

static int check_str(const char *got, const char *want, int line) {
    if (got == NULL || want == NULL || strcmp(got, want) != 0) {
        printf("      line %d: got \"%s\", expected \"%s\"\n", line, got ? got : "(null)",
               want ? want : "(null)");
        failures++;
        return 0;
    }
    return 1;
}

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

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

static void test_publish_reaches_matching_subscribers_with_their_context(void) {
    event_bus_t bus;
    bus_init(&bus);
    recorder_t led = {0}, logger = {0};
    check(bus_subscribe(&bus, EVT_BATTERY_LOW, record, &led), __LINE__);
    check(bus_subscribe(&bus, EVT_BATTERY_LOW, record, &logger), __LINE__); /* same fn, other ctx */
    check_eq((uintmax_t)bus_publish(&bus, EVT_BATTERY_LOW, 13900), 2, __LINE__);
    check_eq((uintmax_t)led.last_value, 13900, __LINE__);
    check_eq((uintmax_t)logger.calls, 1, __LINE__);
    check_eq((uintmax_t)bus_publish(&bus, EVT_GPS_LOST, 0), 0, __LINE__);
    check_eq((uintmax_t)led.calls, 1, __LINE__);
}

static void test_order_and_wildcard(void) {
    event_bus_t bus;
    bus_init(&bus);
    char trace[16] = "";
    check(bus_subscribe(&bus, EVT_GPS_LOST, tag_a, trace), __LINE__);
    check(bus_subscribe(&bus, EVT_ANY, tag_b, trace), __LINE__);
    check_eq((uintmax_t)bus_publish(&bus, EVT_GPS_LOST, 0), 2, __LINE__);
    check_str(trace, "AB", __LINE__);
    check_eq((uintmax_t)bus_publish(&bus, EVT_BATTERY_LOW, 0), 1, __LINE__);
    check_str(trace, "ABB", __LINE__);
}

static void test_rejects_duplicates_null_and_overflow(void) {
    event_bus_t bus;
    bus_init(&bus);
    recorder_t r[BUS_MAX_SUBSCRIBERS + 1];
    memset(r, 0, sizeof r);
    check(!bus_subscribe(&bus, 1, NULL, &r[0]), __LINE__);
    check(bus_subscribe(&bus, 1, record, &r[0]), __LINE__);
    check(!bus_subscribe(&bus, 1, record, &r[0]), __LINE__);
    for (size_t i = 1; i < BUS_MAX_SUBSCRIBERS; i++) {
        check(bus_subscribe(&bus, 1, record, &r[i]), __LINE__);
    }
    check(!bus_subscribe(&bus, 1, record, &r[BUS_MAX_SUBSCRIBERS]), __LINE__);
    check_eq((uintmax_t)bus.count, (uintmax_t)BUS_MAX_SUBSCRIBERS, __LINE__);
}

static void test_unsubscribe_keeps_order(void) {
    event_bus_t bus;
    bus_init(&bus);
    char trace[16] = "";
    char other[16] = "";
    check(bus_subscribe(&bus, 1, tag_a, trace), __LINE__);
    check(bus_subscribe(&bus, 1, tag_b, other), __LINE__);
    check(bus_subscribe(&bus, 1, tag_b, trace), __LINE__);
    check(bus_unsubscribe(&bus, 1, tag_b, other), __LINE__);
    check(!bus_unsubscribe(&bus, 1, tag_b, other), __LINE__);
    check(!bus_unsubscribe(&bus, 2, tag_a, trace), __LINE__); /* wrong event */
    check_eq((uintmax_t)bus_publish(&bus, 1, 0), 2, __LINE__);
    check_str(trace, "AB", __LINE__);
    check_str(other, "", __LINE__);
}

int main(void) {
    run("publish reaches matching subscribers with their context",
        test_publish_reaches_matching_subscribers_with_their_context);
    run("order and wildcard", test_order_and_wildcard);
    run("rejects duplicates null and overflow", test_rejects_duplicates_null_and_overflow);
    run("unsubscribe keeps order", test_unsubscribe_keeps_order);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
