#include <stdint.h>
#include <string.h>

#include "api.h"
#include "emb_test.h"

#define SLOT_SIZE 256u

static uint8_t g_a[SLOT_SIZE];
static uint8_t g_b[SLOT_SIZE];
static const uint8_t *const kSlots[2] = {g_a, g_b};

/* Write a header and a payload of `size` bytes (offset by `seed`) into a slot. The slot starts at
 * an odd offset in a bigger buffer in one test, so the header read must not assume alignment. */
static void install(uint8_t *slot, uint32_t version, uint32_t size, uint32_t flags, uint8_t seed) {
    memset(slot, 0xFF, SLOT_SIZE);
    for (uint32_t i = 0; i < size; i++) {
        slot[sizeof(img_hdr_t) + i] = (uint8_t)(i * 7u + seed);
    }
    const img_hdr_t h = {IMG_MAGIC, version, size, crc32_ieee(slot + sizeof(img_hdr_t), size), flags};
    memcpy(slot, &h, sizeof h);
}

static void set_field(uint8_t *slot, size_t offset, uint32_t v) { memcpy(slot + offset, &v, 4); }

TEST(the_provided_crc) {
    CHECK_EQ(crc32_ieee((const uint8_t *)"123456789", 9), 0xCBF43926u);
}

TEST(validity) {
    install(g_a, 1, 100, IMG_CONFIRMED, 3);
    CHECK(image_valid(g_a, SLOT_SIZE));
    g_a[sizeof(img_hdr_t) + 50] ^= 0x01u; /* one flipped bit in the payload */
    CHECK(!image_valid(g_a, SLOT_SIZE));
    install(g_a, 1, 100, IMG_CONFIRMED, 3);
    set_field(g_a, offsetof(img_hdr_t, magic), 0xFFFFFFFFu); /* erased */
    CHECK(!image_valid(g_a, SLOT_SIZE));
    install(g_a, 1, SLOT_SIZE - sizeof(img_hdr_t), 0, 3); /* fills the slot exactly */
    CHECK(image_valid(g_a, SLOT_SIZE));
    set_field(g_a, offsetof(img_hdr_t, size), SLOT_SIZE); /* corrupt size: must not read past */
    CHECK(!image_valid(g_a, SLOT_SIZE));
    set_field(g_a, offsetof(img_hdr_t, size), 0u);
    CHECK(!image_valid(g_a, SLOT_SIZE));
    CHECK(!image_valid(g_a, sizeof(img_hdr_t) - 1u));
}

TEST(unaligned_slot) {
    static uint8_t big[SLOT_SIZE + 1];
    install(g_a, 4, 60, IMG_CONFIRMED, 9);
    memcpy(big + 1, g_a, SLOT_SIZE);
    CHECK(image_valid(big + 1, SLOT_SIZE));
}

TEST(newest_confirmed_wins) {
    const uint8_t tries[2] = {0, 0};
    install(g_a, 3, 80, IMG_CONFIRMED, 1);
    install(g_b, 4, 90, IMG_CONFIRMED, 2);
    CHECK_EQ(select_slot(kSlots, SLOT_SIZE, tries), 1);
    install(g_b, 2, 90, IMG_CONFIRMED, 2);
    CHECK_EQ(select_slot(kSlots, SLOT_SIZE, tries), 0);
    install(g_b, 3, 90, IMG_CONFIRMED, 2);
    CHECK_EQ(select_slot(kSlots, SLOT_SIZE, tries), 0); /* tie: A */
}

TEST(trial_then_rollback) {
    install(g_a, 3, 80, IMG_CONFIRMED, 1);
    install(g_b, 4, 90, 0, 2); /* fresh update, on trial */
    uint8_t tries[2] = {0, 0};
    for (uint8_t t = 0; t < MAX_TRIES; t++) {
        tries[1] = t;
        CHECK_EQ(select_slot(kSlots, SLOT_SIZE, tries), 1);
    }
    tries[1] = MAX_TRIES; /* never confirmed: roll back */
    CHECK_EQ(select_slot(kSlots, SLOT_SIZE, tries), 0);
    install(g_b, 4, 90, IMG_CONFIRMED, 2); /* confirmed: tries no longer matter */
    CHECK_EQ(select_slot(kSlots, SLOT_SIZE, tries), 1);
}

TEST(broken_or_missing_images) {
    const uint8_t tries[2] = {0, 0};
    install(g_a, 3, 80, IMG_CONFIRMED, 1);
    install(g_b, 9, 90, IMG_CONFIRMED, 2);
    g_b[sizeof(img_hdr_t)] ^= 0x80u; /* interrupted download */
    CHECK_EQ(select_slot(kSlots, SLOT_SIZE, tries), 0);
    memset(g_a, 0xFF, SLOT_SIZE);
    CHECK_EQ(select_slot(kSlots, SLOT_SIZE, tries), -1);
    install(g_b, 9, 90, 0, 2);
    const uint8_t exhausted[2] = {0, MAX_TRIES};
    CHECK_EQ(select_slot(kSlots, SLOT_SIZE, exhausted), -1);
}
