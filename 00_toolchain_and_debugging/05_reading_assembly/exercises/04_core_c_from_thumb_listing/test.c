#include <stddef.h>
#include <stdint.h>

#include "api.h"
#include "emb_test.h"

static const int32_t kC_in[] = {0, 1, -1, 32767, 32768, -32768, -32769, 100000, -100000, 2147483647, INT32_MIN, 12345, -12345, -1083986045, 1595245232, -1801389593, -218238462, 212342801, 1646621017, 1371296473, 1650095621, 1965940573, -1499283267};
static const int16_t kC_out[] = {0, 1, -1, 32767, 32767, -32768, -32768, 32767, -32768, 32767, -32768, 12345, -12345, -32768, 32767, -32768, -32768, 32767, 32767, 32767, 32767, 32767, -32768};

static const uint32_t kD_in[] = {0x00000000u, 0x00000001u, 0x00000002u, 0x00000003u, 0x00000004u, 0x00000005u, 0x00000006u, 0x0000012Bu, 0x0000012Cu, 0x0000012Du, 0xFFFFFFFFu, 0xFFFFFFFEu, 0x80000000u, 0x2D1C9AF0u, 0x3BBBE9EAu, 0x96D0CC5Fu, 0x43435CC5u, 0x010C4759u, 0x90FBBD11u, 0xF3FE39C0u, 0x0DD27A65u, 0x6472F1A3u, 0x66237A04u, 0x1A81682Cu, 0xA260CD0Bu, 0x0FEF7928u, 0x3571810Au, 0x298CB3A5u};
static const uint32_t kD_out[] = {0x00000000u, 0x00000000u, 0x00000000u, 0x00000001u, 0x00000001u, 0x00000001u, 0x00000002u, 0x00000063u, 0x00000064u, 0x00000064u, 0x55555555u, 0x55555554u, 0x2AAAAAAAu, 0x0F0988FAu, 0x13E94DF8u, 0x32459975u, 0x166BC997u, 0x00596D1Du, 0x3053E9B0u, 0x5154BDEAu, 0x049B7E21u, 0x217BA5E1u, 0x220BD356u, 0x08D5CD64u, 0x36204459u, 0x054FD30Du, 0x11D08058u, 0x0DD99137u};

TEST(mystery_c_matches_the_listing) {
    for (size_t i = 0; i < sizeof kC_in / sizeof kC_in[0]; i++) {
        CHECK_EQ(mystery_c(kC_in[i]), kC_out[i]);
    }
}

TEST(mystery_d_matches_the_listing) {
    for (size_t i = 0; i < sizeof kD_in / sizeof kD_in[0]; i++) {
        CHECK_EQ(mystery_d(kD_in[i]), kD_out[i]);
    }
}
