/*
 * Exercise 03 - core (30 min) - A static publish/subscribe event bus
 *
 * Decoupling modules with events: the battery monitor publishes EVT_BATTERY_LOW, and the LED
 * driver, the logger and the flight mode manager each react, without the battery code knowing
 * they exist. On an MCU the subscriber table is static: no heap, fixed capacity.
 *
 *     #define BUS_MAX_SUBSCRIBERS 8
 *
 *     typedef void (*event_handler_t)(void *ctx, uint16_t event, int32_t value);
 *
 *     typedef struct {
 *         struct { uint16_t event; event_handler_t fn; void *ctx; } subs[BUS_MAX_SUBSCRIBERS];
 *         size_t count;
 *     } event_bus_t;
 *
 *     void   bus_init(event_bus_t *bus);
 *     bool   bus_subscribe(event_bus_t *bus, uint16_t event, event_handler_t fn, void *ctx);
 *     bool   bus_unsubscribe(event_bus_t *bus, uint16_t event, event_handler_t fn, void *ctx);
 *     // returns handlers called
 *     size_t bus_publish(const event_bus_t *bus, uint16_t event, int32_t value);
 *
 * RULES
 *   - bus_subscribe fails (returns false) if the table is full, fn is NULL, or the exact same
 *     (event, fn, ctx) triple is already subscribed.
 *   - Handlers for an event are called in subscription order. The same function may be subscribed
 *     with different contexts, and each one is a separate subscriber.
 *   - bus_unsubscribe removes the matching triple and keeps the remaining subscribers in order.
 *     It returns false if the triple wasn't subscribed.
 *   - EVT_ANY (0xFFFF) subscribes to every event.
 *
 *   Expected complexity: O(capacity) per operation.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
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

/* ===================== YOUR CODE ===================== */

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

/* ============ CHECKS (no need to edit below) ============ */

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

/*
 * HINTS (read one at a time)
 *
 * 1. Store subscribers in a dense array [0, count). Unsubscribe shifts the tail down by one
 *    (memmove) to keep the order.
 *
 * 2. In bus_publish, match s->event == event || s->event == EVT_ANY.
 *
 * 3. Comparing function pointers with == is fine, and so is comparing void * contexts.
 */
