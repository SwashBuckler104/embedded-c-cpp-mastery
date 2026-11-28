#include "api.h"
#include "emb_test.h"

TEST(sixteen_times_oversampling) {
    uint32_t brr = 0;
    int32_t err = 0;
    REQUIRE(uart_brr(42000000u, 115200u, false, &brr, &err));
    CHECK_EQ(brr, 365);
    CHECK(err < 0 && err > -2000);
    REQUIRE(uart_brr(16000000u, 9600u, false, &brr, &err));
    CHECK_EQ(brr, 1667); /* 16e6 / 9600 = 1666.67 */
    CHECK(err > -500 && err < 0);
    REQUIRE(uart_brr(84000000u, 1000000u, false, &brr, &err));
    CHECK_EQ(brr, 84);
    CHECK_EQ(err, 0);
}

TEST(eight_times_oversampling) {
    uint32_t brr = 0;
    int32_t err = 0;
    /* 84 MHz, 921600 baud: D = round(168e6 / 921600) = 182 = 0xB6: BRR = 0xB0 | (6 >> 1) = 0xB3 */
    REQUIRE(uart_brr(84000000u, 921600u, true, &brr, &err));
    CHECK_EQ(brr, 0xB3);
    CHECK(err > -3000 && err < 3000);
    REQUIRE(uart_brr(16000000u, 2000000u, true, &brr, &err)); /* D = 16: USARTDIV = 2 */
    CHECK_EQ(brr, 0x10);
    CHECK_EQ(err, 0);
}

TEST(rejected_configurations) {
    uint32_t brr = 0;
    int32_t err = 0;
    CHECK(!uart_brr(16000000u, 2000000u, false, &brr, &err)); /* USARTDIV < 1 at 16x */
    CHECK(!uart_brr(8000000u, 921600u, false, &brr, &err));   /* BRR 9 for 8.68: error -3.5 % */
    CHECK(!uart_brr(16000000u, 0u, false, &brr, &err));
}
