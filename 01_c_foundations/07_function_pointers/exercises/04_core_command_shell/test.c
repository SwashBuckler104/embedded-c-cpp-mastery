#include <stdlib.h>
#include <string.h>

#include "api.h"
#include "emb_test.h"

typedef struct {
    long rate;
    int led;
    char last_args[64];
    int calls;
} shell_dev_t;

static void remember(shell_dev_t *d, int argc, char *argv[]) {
    d->last_args[0] = '\0';
    for (int i = 0; i < argc; i++) {
        strcat(d->last_args, i ? "|" : "");
        strcat(d->last_args, argv[i]);
    }
    d->calls++;
}

static int h_set(void *ctx, int argc, char *argv[]) {
    shell_dev_t *d = ctx;
    remember(d, argc, argv);
    if (strcmp(argv[1], "rate") == 0) {
        d->rate = strtol(argv[2], NULL, 10);
        return 0;
    }
    return 1; /* unknown parameter */
}

static int h_led(void *ctx, int argc, char *argv[]) {
    shell_dev_t *d = ctx;
    remember(d, argc, argv);
    d->led = argc > 1 ? atoi(argv[1]) : !d->led;
    return 0;
}

static const sh_command_t kTable[] = {
    {"set", 2, 2, h_set, "set <param> <value>"},
    {"led", 0, 1, h_led, "led [0|1]  (toggle without argument)"},
};

static sh_status_t run(shell_dev_t *d, const char *text) {
    char line[128];
    strcpy(line, text);
    return sh_execute(kTable, 2, d, line);
}

TEST(dispatches_with_arguments) {
    shell_dev_t d = {0};
    CHECK_EQ(run(&d, "set rate 200"), SH_OK);
    CHECK_EQ(d.rate, 200);
    CHECK_STR(d.last_args, "set|rate|200");
    CHECK_EQ(run(&d, "  led\t 1  "), SH_OK);
    CHECK_EQ(d.led, 1);
    CHECK_EQ(run(&d, "led"), SH_OK);
    CHECK_EQ(d.led, 0);
}

TEST(status_codes) {
    shell_dev_t d = {0};
    CHECK_EQ(run(&d, ""), SH_EMPTY);
    CHECK_EQ(run(&d, "  \t "), SH_EMPTY);
    CHECK_EQ(run(&d, "reboot now"), SH_UNKNOWN);
    CHECK_EQ(run(&d, "SET rate 1"), SH_UNKNOWN); /* case-sensitive */
    CHECK_EQ(run(&d, "set rate"), SH_BAD_ARGS);
    CHECK_EQ(run(&d, "led 1 2"), SH_BAD_ARGS);
    CHECK_EQ(d.calls, 0); /* handlers not called for any of the above */
    CHECK_EQ(run(&d, "set gain 2"), SH_HANDLER_ERROR);
    CHECK_EQ(d.calls, 1);
}

TEST(token_limit) {
    shell_dev_t d = {0};
    CHECK_EQ(run(&d, "a b c d e f g h"), SH_UNKNOWN);         /* exactly 8 tokens */
    CHECK_EQ(run(&d, "a b c d e f g h i"), SH_TOO_MANY_TOKENS); /* 9 */
    CHECK_EQ(run(&d, "led 1 2 3 4 5 6 7 8"), SH_TOO_MANY_TOKENS);
    CHECK_EQ(d.calls, 0);
}
