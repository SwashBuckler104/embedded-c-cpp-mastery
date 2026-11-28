#include <stdlib.h>
#include <string.h>

#include "api.h"
#include "emb_test.h"

TEST(checksum) {
    const uint8_t d[] = {1, 2, 3};
    CHECK_EQ(packet_checksum(d, 3), ~6u);
    CHECK_EQ(packet_checksum(NULL, 0), 0xFFFFFFFFu);
}

TEST(create_copies_payload) {
    const uint8_t d[] = {10, 20, 30, 40};
    packet_t *p = packet_create(0x42, d, sizeof d);
    REQUIRE(p != NULL);
    CHECK_EQ(p->id, 0x42);
    CHECK_EQ(p->len, 4);
    CHECK_MEM(p->data, d, 4);
    CHECK_EQ(p->crc, packet_checksum(d, 4));
    packet_destroy(p);
}

TEST(create_empty) {
    packet_t *p = packet_create(1, NULL, 0);
    REQUIRE(p != NULL);
    CHECK_EQ(p->len, 0);
    CHECK_EQ(p->crc, 0xFFFFFFFFu);
    packet_destroy(p);
}

TEST(append_grows_and_updates_crc) {
    const uint8_t a[] = {1, 2};
    const uint8_t b[] = {3, 4, 5};
    packet_t *p = packet_create(7, a, sizeof a);
    REQUIRE(p != NULL);
    packet_t *q = packet_append(p, b, sizeof b);
    REQUIRE(q != NULL);
    const uint8_t all[] = {1, 2, 3, 4, 5};
    CHECK_EQ(q->len, 5);
    CHECK_MEM(q->data, all, 5);
    CHECK_EQ(q->crc, packet_checksum(all, 5));
    CHECK_EQ(q->id, 7);
    packet_destroy(q);
}

TEST(size_limits) {
    CHECK(packet_create(1, NULL, 65536) == NULL);
    uint8_t *big = calloc(65535, 1);
    REQUIRE(big != NULL);
    packet_t *p = packet_create(1, big, 65535);
    REQUIRE(p != NULL);
    const uint8_t one = 9;
    CHECK(packet_append(p, &one, 1) == NULL); /* would exceed 65535 */
    CHECK_EQ(p->len, 65535);                  /* original intact */
    packet_destroy(p);
    free(big);
}
