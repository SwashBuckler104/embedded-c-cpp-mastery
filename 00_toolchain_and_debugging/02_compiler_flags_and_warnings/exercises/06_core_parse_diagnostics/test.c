#include <string.h>

#include "api.h"
#include "emb_test.h"

static void check_message(const diag_t *d, const char *expected) {
    CHECK_EQ(d->message_len, strlen(expected));
    CHECK(d->message != NULL && strncmp(d->message, expected, d->message_len) == 0);
}

TEST(gcc_warning) {
    diag_t d;
    REQUIRE(parse_diagnostic(
        "src/imu.c:42:17: warning: conversion from 'int' to 'uint8_t' may change value [-Wconversion]",
        &d));
    CHECK_STR(d.file, "src/imu.c");
    CHECK_EQ(d.line, 42);
    CHECK_EQ(d.col, 17);
    CHECK_EQ(d.kind, DIAG_WARNING);
    CHECK_STR(d.flag, "-Wconversion");
    check_message(&d, "conversion from 'int' to 'uint8_t' may change value");
}

TEST(werror_spellings_are_normalised) {
    diag_t d;
    REQUIRE(parse_diagnostic("a.c:1:2: error: x [-Werror=sign-compare]", &d));
    CHECK_EQ(d.kind, DIAG_ERROR);
    CHECK_STR(d.flag, "-Wsign-compare");
    check_message(&d, "x");
    REQUIRE(parse_diagnostic("src/uart.c:7:13: error: unused function 'crc' [-Werror,-Wunused-function]\n",
                             &d));
    CHECK_STR(d.flag, "-Wunused-function");
    check_message(&d, "unused function 'crc'");
}

TEST(no_flag_fatal_and_note) {
    diag_t d;
    REQUIRE(parse_diagnostic("src/main.c:3:10: fatal error: board.h: No such file or directory", &d));
    CHECK_EQ(d.kind, DIAG_FATAL);
    CHECK_STR(d.flag, "");
    check_message(&d, "board.h: No such file or directory");
    REQUIRE(parse_diagnostic("src/main.c:9:5: note: in expansion of macro 'CHECK'", &d));
    CHECK_EQ(d.kind, DIAG_NOTE);
}

TEST(colons_in_paths_and_non_flag_brackets) {
    diag_t d;
    REQUIRE(parse_diagnostic("C:/work/fw/src/a.c:1:2: warning: missing braces [-Wmissing-braces]", &d));
    CHECK_STR(d.file, "C:/work/fw/src/a.c");
    CHECK_EQ(d.line, 1);
    REQUIRE(parse_diagnostic("x.c:5:1: warning: index [i] out of range", &d));
    CHECK_STR(d.flag, "");
    check_message(&d, "index [i] out of range");
    REQUIRE(parse_diagnostic("x.c:5:1: warning: bad thing [clang-diagnostic-foo]", &d));
    CHECK_STR(d.flag, "");
    check_message(&d, "bad thing [clang-diagnostic-foo]");
}

TEST(non_diagnostic_lines_rejected) {
    diag_t d = {.line = 777};
    CHECK(!parse_diagnostic("In file included from src/main.c:1:", &d));
    CHECK(!parse_diagnostic("make: *** [Makefile:12: all] Error 1", &d));
    CHECK(!parse_diagnostic("", &d));
    CHECK(!parse_diagnostic("a.c:1:2: remark: whatever", &d));
    CHECK(!parse_diagnostic("a.c:x:2: warning: y", &d));
    CHECK_EQ(d.line, 777);
}

TEST(file_name_too_long_rejected) {
    char line[400];
    memset(line, 'p', 200);
    strcpy(line + 200, ".c:1:1: warning: w [-Wall]");
    diag_t d;
    CHECK(!parse_diagnostic(line, &d));
}
