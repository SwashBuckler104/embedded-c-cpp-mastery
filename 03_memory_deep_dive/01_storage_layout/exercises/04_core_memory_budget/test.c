#include <stdint.h>

#include "api.h"
#include "emb_test.h"

static const mem_config_t kF401 = {512u * 1024u, 96u * 1024u, 4096u, 0u};

TEST(typical_image) {
    const image_sizes_t img = {40000u, 6000u, 1200u, 20000u};
    const budget_t b = compute_budget(&img, &kF401);
    CHECK_EQ(b.flash_used, 40000u + 6000u + 1200u);
    CHECK_EQ(b.ram_used, 1200u + 20000u + 4096u);
    CHECK_EQ(b.flash_free, 512u * 1024u - 47200u);
    CHECK_EQ(b.ram_free, 96u * 1024u - 25296u);
    CHECK(b.fits);
}

TEST(sections_are_padded_to_4) {
    const image_sizes_t img = {1u, 2u, 3u, 5u};
    const mem_config_t cfg = {1024u, 1024u, 6u, 1u};
    const budget_t b = compute_budget(&img, &cfg);
    CHECK_EQ(b.flash_used, 4u + 4u + 4u);
    CHECK_EQ(b.ram_used, 4u + 8u + 8u + 4u);
}

TEST(ram_overflow_detected) {
    const image_sizes_t img = {1000u, 0u, 50000u, 50000u}; /* 100 KB of RAM data */
    const budget_t b = compute_budget(&img, &kF401);
    CHECK(!b.fits);
    CHECK_EQ(b.ram_free, 0u);
    CHECK(b.flash_free > 0u);
}

TEST(exact_fit_and_no_wraparound) {
    const image_sizes_t exact = {512u * 1024u - 8u, 0u, 8u, 96u * 1024u - 8u - 4096u};
    CHECK(compute_budget(&exact, &kF401).fits);
    const image_sizes_t absurd = {SIZE_MAX - 1u, SIZE_MAX - 1u, 4u, 0u};
    const budget_t b = compute_budget(&absurd, &kF401);
    CHECK(!b.fits);
    CHECK_EQ(b.flash_free, 0u);
}
