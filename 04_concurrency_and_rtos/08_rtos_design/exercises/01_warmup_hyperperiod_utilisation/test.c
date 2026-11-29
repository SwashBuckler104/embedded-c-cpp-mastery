#include "api.h"
#include "emb_test.h"

TEST(hyperperiod_of_typical_rates) {
    /* 1 kHz, 400 Hz, 50 Hz, 20 Hz in microseconds */
    const periodic_t set[] = {{100, 1000}, {300, 2500}, {2000, 20000}, {5000, 50000}};
    CHECK_EQ(hyperperiod(set, 4), 100000u);
    const periodic_t coprime[] = {{1, 7}, {1, 11}, {1, 13}};
    CHECK_EQ(hyperperiod(coprime, 3), 1001u);
    const periodic_t one[] = {{1, 42}};
    CHECK_EQ(hyperperiod(one, 1), 42u);
}

TEST(hyperperiod_edge_cases) {
    CHECK_EQ(hyperperiod(NULL, 0), 0u);
    const periodic_t zero[] = {{1, 10}, {1, 0}};
    CHECK_EQ(hyperperiod(zero, 2), 0u);
    /* three primes just below 2^32: their product overflows 64 bits */
    const periodic_t big[] = {{1, 4294967291u}, {1, 4294967279u}, {1, 4294967231u}};
    CHECK_EQ(hyperperiod(big, 3), 0u);
    const periodic_t two_big[] = {{1, 4294967291u}, {1, 4294967279u}};
    CHECK_EQ(hyperperiod(two_big, 2), (uint64_t)4294967291u * 4294967279u);
}

TEST(utilisation_rounds_up) {
    const periodic_t set[] = {{1, 3}, {1, 3}, {1, 3}};
    CHECK_EQ(utilisation_ppm(set, 3), 1000002u); /* 333334 x 3: never under-estimates */
    const periodic_t exact[] = {{1, 4}, {2, 8}};
    CHECK_EQ(utilisation_ppm(exact, 2), 500000u);
    CHECK_EQ(utilisation_ppm(NULL, 0), 0u);
}

TEST(liu_layland) {
    const periodic_t ok3[] = {{1, 4}, {1, 5}, {2, 10}}; /* 0.65 <= 0.7798 */
    CHECK(ll_test(ok3, 3));
    const periodic_t over3[] = {{1, 4}, {2, 6}, {3, 12}}; /* 0.8333 > 0.7798, yet RTA passes */
    CHECK(!ll_test(over3, 3));
    const periodic_t full1[] = {{10, 10}};
    CHECK(ll_test(full1, 1));
    const periodic_t two[] = {{4, 10}, {6, 14}}; /* 0.4 + 0.428572 = 0.828572 > 0.828427 */
    CHECK(!ll_test(two, 2));
    periodic_t many[10];
    for (int i = 0; i < 10; i++) {
        many[i] = (periodic_t){69, 1000}; /* 0.69 total: under ln 2 */
    }
    CHECK(ll_test(many, 10));
}
