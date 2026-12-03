#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <string.h>

#include "emb/nested_cmake.h"
#include "emb_test.h"
#include "variant.h" /* VARIANT_DIR: "exercise" or "solution" */

static void build_variant(const char *defs, const char *expected) {
    char here[1024], src[1200], bdir[1024], cmd[4096], out[4096];
    emb_dir_of(__FILE__, here, sizeof here);
    snprintf(src, sizeof src, "%s/%s", here, VARIANT_DIR);
    emb_make_build_dir(bdir, sizeof bdir);
    REQUIRE(bdir[0] != '\0');
    int built = emb_cmake_build(src, bdir, defs);
    CHECK_EQ(built, 0);
    if (built == 0) {
        snprintf(cmd, sizeof cmd, "'%s/log_demo'", bdir);
        CHECK_EQ(emb_run(cmd, out, sizeof out), 0);
        if (strstr(out, expected) == NULL) {
            printf("with %s: expected \"%s\", got \"%s\"\n", defs, expected, out);
        }
        CHECK(strstr(out, expected) != NULL);
    }
    snprintf(cmd, sizeof cmd, "rm -rf '%s'", bdir);
    emb_run(cmd, out, sizeof out);
}

TEST(debug_is_verbose) { build_variant("-DCMAKE_BUILD_TYPE=Debug", "log: uart verbose\n"); }

TEST(release_is_quiet) { build_variant("-DCMAKE_BUILD_TYPE=Release", "log: uart quiet\n"); }

TEST(disabled_uses_the_null_backend) {
    build_variant("-DCMAKE_BUILD_TYPE=Debug -DLOG_ENABLED=OFF", "log: null\n");
}
