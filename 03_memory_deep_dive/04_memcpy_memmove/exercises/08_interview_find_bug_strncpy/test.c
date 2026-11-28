#include <stdlib.h>
#include <string.h>

#include "api.h"
#include "emb_test.h"

TEST(short_name) {
    device_t *d = malloc(sizeof *d);
    REQUIRE(d != NULL);
    CHECK(device_set_name(d, "imu0"));
    CHECK_STR(d->name, "imu0");
    CHECK_EQ(device_name_len(d), 4);
    free(d);
}

TEST(long_name_is_truncated_and_terminated) {
    device_t *d = malloc(sizeof *d); /* name is the last member: ASan sees reads past it */
    REQUIRE(d != NULL);
    CHECK(!device_set_name(d, "barometer_left"));
    CHECK_EQ(device_name_len(d), NAME_CAP - 1);
    CHECK_STR(d->name, "baromet");
    free(d);
}

TEST(exact_fit_boundary) {
    device_t *d = malloc(sizeof *d);
    REQUIRE(d != NULL);
    CHECK(device_set_name(d, "1234567"));  /* 7 chars + NUL fits */
    CHECK(!device_set_name(d, "12345678")); /* 8 chars does not */
    CHECK_EQ(device_name_len(d), 7);
    free(d);
}
