#include <stdint.h>

#include "api.h"
#include "emb_test.h"

static const cache_cfg_t kM7 = {16384, 32, 4};
static const cache_cfg_t kL1d = {32768, 64, 8};

TEST(geometry) {
    uint32_t sets = 0;
    unsigned off = 0, idx = 0;
    REQUIRE(cache_geometry(kM7, &sets, &off, &idx));
    CHECK_EQ(sets, 128u);
    CHECK_EQ(off, 5u);
    CHECK_EQ(idx, 7u);
    REQUIRE(cache_geometry(kL1d, &sets, &off, &idx));
    CHECK_EQ(sets, 64u);
    CHECK_EQ(off, 6u);
    CHECK_EQ(idx, 6u);
    REQUIRE(cache_geometry((cache_cfg_t){4096, 32, 128}, &sets, &off, &idx)); /* fully associative */
    CHECK_EQ(sets, 1u);
    CHECK_EQ(idx, 0u);
    CHECK(!cache_geometry((cache_cfg_t){12288, 32, 4}, &sets, &off, &idx));
    CHECK(!cache_geometry((cache_cfg_t){16384, 24, 4}, &sets, &off, &idx));
    CHECK(!cache_geometry((cache_cfg_t){16384, 2, 4}, &sets, &off, &idx));
    CHECK(!cache_geometry((cache_cfg_t){16384, 32, 0}, &sets, &off, &idx));
    CHECK(!cache_geometry((cache_cfg_t){1024, 64, 32}, &sets, &off, &idx));
}

TEST(splitting) {
    cache_addr_t a = cache_split(kM7, 0x20001234u);
    CHECK_EQ(a.offset, 0x14u);
    CHECK_EQ(a.set, 0x11u);
    CHECK_EQ(a.tag, 0x20001u);
    const cache_addr_t b = cache_split(kM7, 0x20003234u); /* 8 KiB later: same set */
    CHECK_EQ(b.set, a.set);
    CHECK_NE(b.tag, a.tag);
    a = cache_split(kL1d, 0x7FFD12345678ull);
    CHECK_EQ(a.offset, 0x38u);
    CHECK_EQ(a.set, 0x19u);
    CHECK_EQ(a.tag, 0x7FFD12345ull);
}

TEST(alias_stride) {
    CHECK_EQ(cache_alias_stride(kM7), 4096u);
    CHECK_EQ(cache_alias_stride(kL1d), 4096u);
    CHECK_EQ(cache_alias_stride((cache_cfg_t){4096, 32, 1}), 4096u);
    for (uint64_t k = 0; k < 4; k++) {
        CHECK_EQ(cache_split(kM7, 0x20000040u + k * 4096u).set, cache_split(kM7, 0x20000040u).set);
    }
}
