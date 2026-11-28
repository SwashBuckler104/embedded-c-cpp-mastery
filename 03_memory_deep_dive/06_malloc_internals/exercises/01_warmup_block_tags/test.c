#include "api.h"
#include "emb_test.h"

TEST(round_trip) {
    for (size_t size = 16; size < 100000; size += 8) {
        const uint32_t a = tag_pack(size, true);
        const uint32_t f = tag_pack(size, false);
        if (tag_size(a) != size || !tag_alloc(a) || tag_size(f) != size || tag_alloc(f)) {
            CHECK_EQ(tag_size(a), size);
            CHECK(tag_alloc(a));
            CHECK(!tag_alloc(f));
            return;
        }
    }
}

TEST(known_encodings) {
    CHECK_EQ(tag_pack(24, true), 25u);
    CHECK_EQ(tag_pack(4096, false), 4096u);
    CHECK_EQ(tag_size(0x7u | 0x40u), 0x40u); /* flag bits never leak into the size */
    CHECK_EQ(tag_size(0u), 0u);              /* the epilogue's size */
}
