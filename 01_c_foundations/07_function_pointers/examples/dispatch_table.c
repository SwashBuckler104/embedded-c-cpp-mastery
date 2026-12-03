/*
 * dispatch_table.c - a const table of {name, handler} instead of a long if/else
 *
 * Adding a command is one line in the table, the table can live in flash,
 * and the dispatcher is a short loop that never changes.
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g dispatch_table.c -o dispatch_table && ./dispatch_table
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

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

int main(void) {
    device_t dev = {0};
    int rc = dispatch(&dev, "set", 1500); /* call first: argument order is unspecified */
    printf("dispatch(\"set\", 1500)  = %d   (dev.setpoint is now %d)\n", rc, (int)dev.setpoint);
    printf("dispatch(\"led\", 1)     = %d\n", dispatch(&dev, "led", 1));
    printf("dispatch(\"led\", 5)     = %d   (the handler rejects the argument)\n",
           dispatch(&dev, "led", 5));
    printf("dispatch(\"reboot\", 0)  = %d   (unknown command)\n", dispatch(&dev, "reboot", 0));
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   dispatch("set", 1500)  = 0   (dev.setpoint is now 1500)
 *   dispatch("led", 1)     = 0
 *   dispatch("led", 5)     = -1   (the handler rejects the argument)
 *   dispatch("reboot", 0)  = -2   (unknown command)
 */
