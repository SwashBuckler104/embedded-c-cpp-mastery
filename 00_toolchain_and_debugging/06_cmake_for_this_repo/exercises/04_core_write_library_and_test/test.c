#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <string.h>

#include "emb/nested_cmake.h"
#include "emb_test.h"
#include "variant.h" /* VARIANT_DIR: "exercise" or "solution" */

TEST(library_application_and_labelled_test) {
    char here[1024], src[1200], bdir[1024], cmd[4096], out[8192];
    emb_dir_of(__FILE__, here, sizeof here);
    snprintf(src, sizeof src, "%s/%s", here, VARIANT_DIR);
    emb_make_build_dir(bdir, sizeof bdir);
    REQUIRE(bdir[0] != '\0');
    int built = emb_cmake_build(src, bdir, "");
    CHECK_EQ(built, 0);
    if (built == 0) {
        snprintf(cmd, sizeof cmd, "ctest --test-dir '%s' -L unit", bdir);
        CHECK_EQ(emb_run(cmd, out, sizeof out), 0);
        CHECK(strstr(out, "100% tests passed, 0 tests failed out of 1") != NULL);
        CHECK(strstr(out, "filter_test") != NULL);

        snprintf(cmd, sizeof cmd, "'%s/filter_demo'", bdir);
        CHECK_EQ(emb_run(cmd, out, sizeof out), 0);
        CHECK(strstr(out, "filter_demo: y=899") != NULL);
    }
    snprintf(cmd, sizeof cmd, "rm -rf '%s'", bdir);
    emb_run(cmd, out, sizeof out);
}
