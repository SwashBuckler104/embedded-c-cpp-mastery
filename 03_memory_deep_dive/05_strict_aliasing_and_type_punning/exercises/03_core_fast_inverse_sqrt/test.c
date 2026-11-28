#include <math.h>

#include "api.h"
#include "emb_test.h"

static double rel_err(float approx, float x) {
    const double exact = 1.0 / sqrt((double)x);
    return fabs((double)approx - exact) / exact;
}

TEST(accuracy_over_range) {
    double worst1 = 0.0;
    double worst3 = 0.0;
    for (double x = 1e-6; x < 1e6; x *= 1.37) {
        const double e1 = rel_err(fast_rsqrt((float)x, 1), (float)x);
        const double e3 = rel_err(fast_rsqrt((float)x, 3), (float)x);
        worst1 = e1 > worst1 ? e1 : worst1;
        worst3 = e3 > worst3 ? e3 : worst3;
    }
    CHECK(worst1 < 2e-3);
    CHECK(worst3 < 1e-5);
}

TEST(zero_iterations_is_the_raw_guess) {
    CHECK(rel_err(fast_rsqrt(4.0f, 0), 4.0f) < 0.04); /* within ~3.5% before refinement */
    CHECK_NEAR(fast_rsqrt(4.0f, 3), 0.5f, 1e-5);
}
