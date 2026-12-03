/*
 * Solution 06 - Pick a firmware slot: A/B images with rollback
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define IMG_MAGIC 0x31474D49u /* "IMG1" in little-endian byte order */
#define IMG_CONFIRMED 1u
#define MAX_TRIES 3u

typedef struct {
    uint32_t magic;
    uint32_t version;
    uint32_t size;
    uint32_t crc32;
    uint32_t flags;
} img_hdr_t;

/* Provided: CRC-32 as used by Ethernet and zlib (reflected, polynomial 0xEDB88320,
 * initial value and final XOR 0xFFFFFFFF). crc32_ieee("123456789", 9) == 0xCBF43926. */
static inline uint32_t crc32_ieee(const uint8_t *p, size_t n) {
    uint32_t crc = 0xFFFFFFFFu;
    for (size_t i = 0; i < n; i++) {
        crc ^= p[i];
        for (int b = 0; b < 8; b++) {
            crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
        }
    }
    return ~crc;
}

/* ===================== SOLUTION ===================== */

static img_hdr_t read_header(const uint8_t *slot) {
    img_hdr_t h;
    memcpy(&h, slot, sizeof h); /* no alignment or aliasing assumptions */
    return h;
}

bool image_valid(const uint8_t *slot, size_t slot_size) {
    if (slot_size < sizeof(img_hdr_t)) {
        return false;
    }
    const img_hdr_t h = read_header(slot);
    if (h.magic != IMG_MAGIC || h.size == 0u || h.size > slot_size - sizeof h) {
        return false;
    }
    return crc32_ieee(slot + sizeof h, h.size) == h.crc32;
}

int select_slot(const uint8_t *const slots[2], size_t slot_size, const uint8_t tries[2]) {
    bool bootable[2];
    uint32_t version[2] = {0, 0};
    for (int i = 0; i < 2; i++) {
        bootable[i] = false;
        if (!image_valid(slots[i], slot_size)) {
            continue;
        }
        const img_hdr_t h = read_header(slots[i]);
        version[i] = h.version;
        bootable[i] = (h.flags & IMG_CONFIRMED) != 0u || tries[i] < MAX_TRIES;
    }
    if (bootable[0] && bootable[1]) {
        return version[1] > version[0] ? 1 : 0;
    }
    if (bootable[0]) {
        return 0;
    }
    return bootable[1] ? 1 : -1;
}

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
    const img_hdr_t h = {
        IMG_MAGIC, version, size, crc32_ieee(slot + sizeof(img_hdr_t), size), flags,
    };
    memcpy(slot, &h, sizeof h);
}

static void set_field(uint8_t *slot, size_t offset, uint32_t v) { memcpy(slot + offset, &v, 4); }

static void test_the_provided_crc(void) {
    check_eq((uintmax_t)crc32_ieee((const uint8_t *)"123456789", 9), 0xCBF43926u, __LINE__);
}

static void test_validity(void) {
    install(g_a, 1, 100, IMG_CONFIRMED, 3);
    check(image_valid(g_a, SLOT_SIZE), __LINE__);
    g_a[sizeof(img_hdr_t) + 50] ^= 0x01u; /* one flipped bit in the payload */
    check(!image_valid(g_a, SLOT_SIZE), __LINE__);
    install(g_a, 1, 100, IMG_CONFIRMED, 3);
    set_field(g_a, offsetof(img_hdr_t, magic), 0xFFFFFFFFu); /* erased */
    check(!image_valid(g_a, SLOT_SIZE), __LINE__);
    install(g_a, 1, SLOT_SIZE - sizeof(img_hdr_t), 0, 3); /* fills the slot exactly */
    check(image_valid(g_a, SLOT_SIZE), __LINE__);
    set_field(g_a, offsetof(img_hdr_t, size), SLOT_SIZE); /* corrupt size: must not read past */
    check(!image_valid(g_a, SLOT_SIZE), __LINE__);
    set_field(g_a, offsetof(img_hdr_t, size), 0u);
    check(!image_valid(g_a, SLOT_SIZE), __LINE__);
    check(!image_valid(g_a, sizeof(img_hdr_t) - 1u), __LINE__);
}

static void test_unaligned_slot(void) {
    static uint8_t big[SLOT_SIZE + 1];
    install(g_a, 4, 60, IMG_CONFIRMED, 9);
    memcpy(big + 1, g_a, SLOT_SIZE);
    check(image_valid(big + 1, SLOT_SIZE), __LINE__);
}

static void test_newest_confirmed_wins(void) {
    const uint8_t tries[2] = {0, 0};
    install(g_a, 3, 80, IMG_CONFIRMED, 1);
    install(g_b, 4, 90, IMG_CONFIRMED, 2);
    check_eq((uintmax_t)select_slot(kSlots, SLOT_SIZE, tries), 1, __LINE__);
    install(g_b, 2, 90, IMG_CONFIRMED, 2);
    check_eq((uintmax_t)select_slot(kSlots, SLOT_SIZE, tries), 0, __LINE__);
    install(g_b, 3, 90, IMG_CONFIRMED, 2);
    check_eq((uintmax_t)select_slot(kSlots, SLOT_SIZE, tries), 0, __LINE__); /* tie: A */
}

static void test_trial_then_rollback(void) {
    install(g_a, 3, 80, IMG_CONFIRMED, 1);
    install(g_b, 4, 90, 0, 2); /* fresh update, on trial */
    uint8_t tries[2] = {0, 0};
    for (uint8_t t = 0; t < MAX_TRIES; t++) {
        tries[1] = t;
        check_eq((uintmax_t)select_slot(kSlots, SLOT_SIZE, tries), 1, __LINE__);
    }
    tries[1] = MAX_TRIES; /* never confirmed: roll back */
    check_eq((uintmax_t)select_slot(kSlots, SLOT_SIZE, tries), 0, __LINE__);
    install(g_b, 4, 90, IMG_CONFIRMED, 2); /* confirmed: tries no longer matter */
    check_eq((uintmax_t)select_slot(kSlots, SLOT_SIZE, tries), 1, __LINE__);
}

static void test_broken_or_missing_images(void) {
    const uint8_t tries[2] = {0, 0};
    install(g_a, 3, 80, IMG_CONFIRMED, 1);
    install(g_b, 9, 90, IMG_CONFIRMED, 2);
    g_b[sizeof(img_hdr_t)] ^= 0x80u; /* interrupted download */
    check_eq((uintmax_t)select_slot(kSlots, SLOT_SIZE, tries), 0, __LINE__);
    memset(g_a, 0xFF, SLOT_SIZE);
    check_eq((uintmax_t)select_slot(kSlots, SLOT_SIZE, tries), (uintmax_t)(-1), __LINE__);
    install(g_b, 9, 90, 0, 2);
    const uint8_t exhausted[2] = {0, MAX_TRIES};
    check_eq((uintmax_t)select_slot(kSlots, SLOT_SIZE, exhausted), (uintmax_t)(-1), __LINE__);
}

int main(void) {
    run("the provided crc", test_the_provided_crc);
    run("validity", test_validity);
    run("unaligned slot", test_unaligned_slot);
    run("newest confirmed wins", test_newest_confirmed_wins);
    run("trial then rollback", test_trial_then_rollback);
    run("broken or missing images", test_broken_or_missing_images);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
