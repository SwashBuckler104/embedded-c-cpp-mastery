/*
 * build_project_template.c - drives a real, stand-alone CMake build of
 * ../project_template (configure, build, ctest, run), twice: with the
 * TELEMETRY_CRC option on and off. It is the same sequence you would type,
 * and shows what an option and a PUBLIC compile definition change.
 */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <string.h>

#include "emb/nested_cmake.h"
#include "emb_test.h"

static void build_and_check(const char *defs, const char *expected_frame) {
    char here[1024], src[1100], bdir[1024], cmd[4096], out[8192];
    emb_dir_of(__FILE__, here, sizeof here);
    snprintf(src, sizeof src, "%s/../project_template", here);
    emb_make_build_dir(bdir, sizeof bdir);
    REQUIRE(bdir[0] != '\0');
    REQUIRE(emb_cmake_build(src, bdir, defs) == 0);

    snprintf(cmd, sizeof cmd, "ctest --test-dir '%s' -L unit --output-on-failure", bdir);
    CHECK_EQ(emb_run(cmd, out, sizeof out), 0);
    CHECK(strstr(out, "100% tests passed") != NULL);

    snprintf(cmd, sizeof cmd, "'%s/telemetry_demo'", bdir);
    CHECK_EQ(emb_run(cmd, out, sizeof out), 0);
    printf("%s", out);
    CHECK(strstr(out, expected_frame) != NULL);

    snprintf(cmd, sizeof cmd, "rm -rf '%s'", bdir);
    emb_run(cmd, out, sizeof out);
}

TEST(template_with_crc) { build_and_check("-DTELEMETRY_CRC=ON", "frame of 6 bytes: 42 03 01 02 03"); }

TEST(template_without_crc) {
    build_and_check("-DTELEMETRY_CRC=OFF", "frame of 5 bytes: 42 03 01 02 03\n");
}
