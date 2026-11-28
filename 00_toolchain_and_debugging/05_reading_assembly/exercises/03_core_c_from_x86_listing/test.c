#include <stddef.h>
#include <stdint.h>

#include "api.h"
#include "emb_test.h"

static const uint32_t kA_in[] = {0x00000000u, 0x00000001u, 0x00000002u, 0x00000003u, 0x00000004u, 0x00000005u, 0x00000007u, 0x00000008u, 0x00000009u, 0x000003E8u, 0x000003FFu, 0x00000400u, 0x00000401u, 0x7FFFFFFFu, 0x80000000u, 0x80000001u, 0xFFFFFFFFu, 0x269E0D37u, 0xA6A3A450u, 0x892F902Bu, 0x81E74EF5u, 0x099950D8u, 0x6F03675Au, 0x11E20B8Fu, 0x6CAD4A26u, 0xF29D0DA9u, 0x658CDA14u, 0xF9EBDACCu, 0xDBC496CBu, 0x4A23D596u, 0x2E44158Bu, 0xA38FD547u, 0x5F557203u, 0x34B9B5DFu, 0x506BF2EFu, 0x7403E430u, 0x4CBD87ADu};
static const uint32_t kA_out[] = {0x00000000u, 0x00000001u, 0x00000002u, 0x00000004u, 0x00000004u, 0x00000008u, 0x00000008u, 0x00000008u, 0x00000010u, 0x00000400u, 0x00000400u, 0x00000400u, 0x00000800u, 0x80000000u, 0x80000000u, 0x00000000u, 0x00000000u, 0x40000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x10000000u, 0x80000000u, 0x20000000u, 0x80000000u, 0x00000000u, 0x80000000u, 0x00000000u, 0x00000000u, 0x80000000u, 0x40000000u, 0x00000000u, 0x80000000u, 0x40000000u, 0x80000000u, 0x80000000u, 0x80000000u};

TEST(mystery_a_matches_the_listing) {
    for (size_t i = 0; i < sizeof kA_in / sizeof kA_in[0]; i++) {
        CHECK_EQ(mystery_a(kA_in[i]), kA_out[i]);
    }
}

static const int16_t kB1[] = {100, -100, 101, -101};
static const int16_t kB2[] = {0, 0, 0};
static const int16_t kB3[] = {32767, -32767, 5, -5};
static const int16_t kB4[] = {19293, -20986, 13042, 18339, -16770, -27403, 4878, -13090, 1652, -320, 24586, -10257, 15037, -3353, -13897, 7141, 31469, -27970, -25030, 783, -5365, -21957, 16852, -10351, -22807, 28395, -723, -5131, -30198, 30279, 11025, -27681, 17339, 3807, 4786, 18947, 24608, 20864, -12206, -10477};
static const int16_t kB5[] = {58, 208, 293, 167, -230, -205, -24, 185, -234, -238, 17, 291, 156, -9, 95, 55, -277, 172, 63, -128, -181, 205, -240, -77, -6};

TEST(mystery_b_matches_the_listing) {
    CHECK_EQ(mystery_b(NULL, 0, 100), 0);
    CHECK_EQ(mystery_b(kB1, 4, 100), 2);
    CHECK_EQ(mystery_b(kB2, 3, -1), 3);
    CHECK_EQ(mystery_b(kB3, 4, 5), 2);
    CHECK_EQ(mystery_b(kB4, 40, 1000), 37);
    CHECK_EQ(mystery_b(kB5, 25, 0), 25);
}
