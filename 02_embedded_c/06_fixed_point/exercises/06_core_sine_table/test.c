#include <math.h>
#include <stdint.h>

#include "api.h"
#include "emb_test.h"

/* sin(i * 90 / 64 degrees) in Q15, i = 0..64 (the last entry saturated to 32767). */
const int16_t kSinQuarter[65] = {
    0, 804, 1608, 2411, 3212, 4011, 4808, 5602,
    6393, 7180, 7962, 8740, 9512, 10279, 11039, 11793,
    12540, 13279, 14010, 14733, 15447, 16151, 16846, 17531,
    18205, 18868, 19520, 20160, 20788, 21403, 22006, 22595,
    23170, 23732, 24279, 24812, 25330, 25833, 26320, 26791,
    27246, 27684, 28106, 28511, 28899, 29269, 29622, 29957,
    30274, 30572, 30853, 31114, 31357, 31581, 31786, 31972,
    32138, 32286, 32413, 32522, 32610, 32679, 32729, 32758,
    32767,
};

static int32_t reference(uint32_t angle) {
    double r = round(sin((double)angle * 2.0 * 3.14159265358979323846 / 65536.0) * 32768.0);
    return r > 32767.0 ? 32767 : (int32_t)r;
}

TEST(cardinal_angles) {
    CHECK_EQ(sin_q15(0), 0);
    CHECK_EQ(sin_q15(16384), 32767);
    CHECK_EQ(sin_q15(32768), 0);
    CHECK_EQ(sin_q15(49152), (int16_t)-32767);
    CHECK_EQ(cos_q15(0), 32767);
    CHECK_EQ(cos_q15(16384), 0);
}

TEST(every_angle_within_four_lsb) {
    int32_t worst_sin = 0, worst_cos = 0;
    for (uint32_t a = 0; a < 65536u; a++) {
        int32_t es = sin_q15((uint16_t)a) - reference(a);
        int32_t ec = cos_q15((uint16_t)a) - reference((a + 16384u) & 0xFFFFu);
        es = es < 0 ? -es : es;
        ec = ec < 0 ? -ec : ec;
        worst_sin = es > worst_sin ? es : worst_sin;
        worst_cos = ec > worst_cos ? ec : worst_cos;
    }
    CHECK(worst_sin <= 4);
    CHECK(worst_cos <= 4);
}

TEST(odd_symmetry) {
    for (uint32_t a = 1; a < 65536u; a += 97u) {
        int32_t s = sin_q15((uint16_t)a);
        int32_t m = sin_q15((uint16_t)(65536u - a));
        CHECK(s + m >= -1 && s + m <= 1);
    }
}
