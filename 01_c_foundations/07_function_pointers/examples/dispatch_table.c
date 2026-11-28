/*
 * dispatch_table.c - a const table of {key, handler} replaces a long
 * if/else or switch. Adding a command is one line, the table can live in
 * flash, and the dispatcher is a loop that never changes.
 */
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "emb_test.h"

typedef struct {
    int32_t setpoint;
    int32_t led;
} device_t;

typedef int (*cmd_handler_t)(device_t *dev, int32_t arg);

static int cmd_set(device_t *d, int32_t arg) {
    d->setpoint = arg;
    return 0;
}
static int cmd_led(device_t *d, int32_t arg) {
    if (arg != 0 && arg != 1) {
        return -1;
    }
    d->led = arg;
    return 0;
}

typedef struct {
    const char *name;
    cmd_handler_t handler;
} command_t;

static const command_t kCommands[] = {
    {"set", cmd_set},
    {"led", cmd_led},
};

static int dispatch(device_t *dev, const char *name, int32_t arg) {
    for (size_t i = 0; i < sizeof kCommands / sizeof kCommands[0]; i++) {
        if (strcmp(kCommands[i].name, name) == 0) {
            return kCommands[i].handler(dev, arg);
        }
    }
    return -2; /* unknown command */
}

TEST(table_dispatch) {
    device_t dev = {0};
    CHECK_EQ(dispatch(&dev, "set", 1500), 0);
    CHECK_EQ(dev.setpoint, 1500);
    CHECK_EQ(dispatch(&dev, "led", 1), 0);
    CHECK_EQ(dispatch(&dev, "led", 5), -1);
    CHECK_EQ(dispatch(&dev, "reboot", 0), -2);
}
