#include "api.h"
#include "emb_test.h"

TEST(matches_compiler_knowledge) {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    CHECK(is_little_endian());
#elif defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
    CHECK(!is_little_endian());
#endif
}

TEST(bytes_in_memory) {
    const uint32_t v = 0xA1B2C3D4u;
    for (unsigned i = 0; i < 4; i++) {
        const unsigned shift = is_little_endian() ? 8u * i : 8u * (3u - i);
        CHECK_EQ(byte_in_memory(v, i), (v >> shift) & 0xFFu);
    }
    CHECK(byte_in_memory(v, 0) != byte_in_memory(v, 3));
}
