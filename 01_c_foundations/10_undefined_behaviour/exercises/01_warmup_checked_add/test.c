#include "api.h"
#include "emb_test.h"

static const int32_t kValues[] = {INT32_MIN, INT32_MIN + 1, -1000000, -2, -1, 0, 1, 2,
                                  1000000, INT32_MAX - 1, INT32_MAX};

TEST(add_matches_64bit_reference) {
    for (size_t i = 0; i < sizeof kValues / sizeof kValues[0]; i++) {
        for (size_t j = 0; j < sizeof kValues / sizeof kValues[0]; j++) {
            const int64_t exact = (int64_t)kValues[i] + kValues[j];
            const int fits = exact >= INT32_MIN && exact <= INT32_MAX;
            int32_t r = 12345;
            const bool ok = add_i32_checked(kValues[i], kValues[j], &r);
            CHECK_EQ(ok, fits);
            CHECK_EQ(r, fits ? (int32_t)exact : 12345);
        }
    }
}

TEST(sub_matches_64bit_reference) {
    for (size_t i = 0; i < sizeof kValues / sizeof kValues[0]; i++) {
        for (size_t j = 0; j < sizeof kValues / sizeof kValues[0]; j++) {
            const int64_t exact = (int64_t)kValues[i] - kValues[j];
            const int fits = exact >= INT32_MIN && exact <= INT32_MAX;
            int32_t r = 12345;
            const bool ok = sub_i32_checked(kValues[i], kValues[j], &r);
            CHECK_EQ(ok, fits);
            CHECK_EQ(r, fits ? (int32_t)exact : 12345);
        }
    }
}
