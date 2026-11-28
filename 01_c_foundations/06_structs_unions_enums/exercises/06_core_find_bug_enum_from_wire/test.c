#include "api.h"
#include "emb_test.h"

TEST(valid_modes) {
    CHECK_EQ(current_limit_for(MODE_IDLE), 0);
    CHECK_EQ(current_limit_for(MODE_TORQUE), 20000);
    CHECK_EQ(current_limit_for(MODE_VELOCITY), 15000);
    CHECK_EQ(current_limit_for(MODE_POSITION), 10000);
}

TEST(every_invalid_byte_is_refused) {
    for (unsigned b = MODE_COUNT; b <= 255u; b++) {
        CHECK_EQ(current_limit_for((uint8_t)b), 0);
    }
}
