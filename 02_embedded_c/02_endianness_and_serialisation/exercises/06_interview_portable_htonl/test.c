#define _POSIX_C_SOURCE 200809L
#include <arpa/inet.h>
#include <string.h>

#include "api.h"
#include "emb_test.h"

TEST(matches_system_functions) {
    const uint32_t vals[] = {0u, 1u, 0x11223344u, 0xFFFFFFFFu, 0x80000000u, 0xDEADBEEFu};
    for (size_t i = 0; i < sizeof vals / sizeof vals[0]; i++) {
        CHECK_EQ(my_htonl(vals[i]), htonl(vals[i]));
        CHECK_EQ(my_ntohl(vals[i]), ntohl(vals[i]));
        const uint16_t h = (uint16_t)vals[i];
        CHECK_EQ(my_htons(h), htons(h));
        CHECK_EQ(my_ntohs(h), ntohs(h));
    }
}

TEST(network_bytes_in_memory) {
    const uint32_t net = my_htonl(0x0A000001u); /* 10.0.0.1 */
    uint8_t b[4];
    memcpy(b, &net, 4);
    const uint8_t want[4] = {10, 0, 0, 1};
    CHECK_MEM(b, want, 4);
}
