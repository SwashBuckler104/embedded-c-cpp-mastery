/*
 * Solution 06 - Sine and cosine from a quarter-wave table
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution -lm && ./solution
 */

#include <math.h>
#include <stdint.h>
#include <stdio.h>

/* EMB-EXTRA-FLAGS: -lm */

/* sin(i * 90 / 64 degrees) in Q15, i = 0..64 (the last entry saturated to 32767). */
static const int16_t kSinQuarter[65] = {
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

/* ===================== SOLUTION ===================== */

/* First-quadrant sine for pos in 0..16384 (16384 = a quarter turn), with
 * linear interpolation between the 65 table entries. */
static int32_t quarter(uint32_t pos) {
    uint32_t i = pos >> 8;   /* 0..64 */
    uint32_t f = pos & 0xFFu; /* interpolation weight, /256 */
    int32_t a = kSinQuarter[i];
    int32_t b = i < 64u ? kSinQuarter[i + 1u] : a;
    return a + (((b - a) * (int32_t)f + 128) >> 8); /* arithmetic shift: GCC/Clang */
}

int16_t sin_q15(uint16_t angle) {
    uint32_t quadrant = (uint32_t)angle >> 14;
    uint32_t pos = angle & 0x3FFFu;
    int32_t v = (quadrant & 1u) ? quarter(16384u - pos) : quarter(pos);
    return (int16_t)(quadrant & 2u ? -v : v);
}

int16_t cos_q15(uint16_t angle) { return sin_q15((uint16_t)(angle + 16384u)); }

/* ============ CHECKS (same as exercise.c) ============ */

static int failures = 0;

static int check(int ok, int line) {
    if (!ok) {
        printf("      line %d: check failed\n", line);
        failures++;
    }
    return ok;
}

static int check_eq(uintmax_t got, uintmax_t want, int line) {
    if (got != want) {
        printf("      line %d: got %jd, expected %jd\n", line, (intmax_t)got, (intmax_t)want);
        failures++;
        return 0;
    }
    return 1;
}

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}


static int32_t reference(uint32_t angle) {
    double r = round(sin((double)angle * 2.0 * 3.14159265358979323846 / 65536.0) * 32768.0);
    return r > 32767.0 ? 32767 : (int32_t)r;
}

static void test_cardinal_angles(void) {
    check_eq((uintmax_t)sin_q15(0), 0, __LINE__);
    check_eq((uintmax_t)sin_q15(16384), 32767, __LINE__);
    check_eq((uintmax_t)sin_q15(32768), 0, __LINE__);
    check_eq((uintmax_t)sin_q15(49152), (uintmax_t)((int16_t)-32767), __LINE__);
    check_eq((uintmax_t)cos_q15(0), 32767, __LINE__);
    check_eq((uintmax_t)cos_q15(16384), 0, __LINE__);
}

static void test_every_angle_within_four_lsb(void) {
    int32_t worst_sin = 0, worst_cos = 0;
    for (uint32_t a = 0; a < 65536u; a++) {
        int32_t es = sin_q15((uint16_t)a) - reference(a);
        int32_t ec = cos_q15((uint16_t)a) - reference((a + 16384u) & 0xFFFFu);
        es = es < 0 ? -es : es;
        ec = ec < 0 ? -ec : ec;
        worst_sin = es > worst_sin ? es : worst_sin;
        worst_cos = ec > worst_cos ? ec : worst_cos;
    }
    check(worst_sin <= 4, __LINE__);
    check(worst_cos <= 4, __LINE__);
}

static void test_odd_symmetry(void) {
    for (uint32_t a = 1; a < 65536u; a += 97u) {
        int32_t s = sin_q15((uint16_t)a);
        int32_t m = sin_q15((uint16_t)(65536u - a));
        check(s + m >= -1 && s + m <= 1, __LINE__);
    }
}

int main(void) {
    run("cardinal angles", test_cardinal_angles);
    run("every angle within four lsb", test_every_angle_within_four_lsb);
    run("odd symmetry", test_odd_symmetry);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
