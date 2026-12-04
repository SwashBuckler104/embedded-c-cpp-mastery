/*
 * Exercise 06 - core (30 min) - Sine and cosine from a quarter-wave table
 *
 * Field-oriented motor control computes sin and cos of the rotor angle every PWM period, at
 * 10-40 kHz, often on cores without an FPU. The standard solution is a small table plus
 * symmetry plus linear interpolation, on a binary angle: a uint16_t where 65536 is one full
 * turn, so angles wrap for free with unsigned arithmetic.
 *
 * The table kSinQuarter[65], just above YOUR CODE, holds sin(i * 90° / 64) in Q15 for
 * i = 0..64 (the last entry is 32767, since +1.0 doesn't fit).
 *
 *      angle (uint16_t):  [qq | iiiiii | ffffffff]
 *                          |    |        └ 8-bit fraction between two table entries
 *                          |    |          (the interpolation weight)
 *                          |    └ 6-bit index into the quarter table
 *                          └ quadrant 0..3
 *
 *      quadrant 0: sin =  table[i]           (rising)
 *      quadrant 1: sin =  table[64 - i]      (falling: mirror)
 *      quadrant 2: sin = -table[i]
 *      quadrant 3: sin = -table[64 - i]
 *
 *     int16_t sin_q15(uint16_t angle);
 *     int16_t cos_q15(uint16_t angle);   // sin(angle + quarter turn)
 *
 * The result must be within 4 LSB of round(32768 * sin(angle)) (saturated to 32767) for every
 * angle. The checks test all 65536.
 *
 * Expected complexity: O(1), no floating point.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise -lm && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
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

/* ===================== YOUR CODE ===================== */

int16_t sin_q15(uint16_t angle) {
    /* TODO: first quadrant only, no interpolation */
    return kSinQuarter[(angle >> 8) & 63u];
}

int16_t cos_q15(uint16_t angle) {
    /* TODO */
    (void)angle;
    return 0;
}

/* ============ CHECKS (no need to edit below) ============ */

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

/*
 * HINTS (read one at a time)
 *
 * 1. Interpolate in the first-quadrant coordinate: for quadrants 1 and 3, mirror the 14-bit
 *    in-quadrant position (16384 - pos) before splitting it into index and fraction.
 *
 * 2. With pos in 0..16384: i = pos >> 8, f = pos & 0xFF, and v = t[i] + (((t[i + 1] - t[i]) * f +
 *    128) >> 8) (for i == 64 there's no next entry: use t[64]).
 *
 * 3. cos_q15(a) is sin_q15((uint16_t)(a + 16384)). The wrap is exactly what binary angles are for.
 */
