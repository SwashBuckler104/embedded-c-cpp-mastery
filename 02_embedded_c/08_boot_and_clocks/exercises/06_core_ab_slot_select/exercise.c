/*
 * Exercise 06 - core (30-40 min) - Pick a firmware slot: A/B images with rollback
 *
 * Over-the-air updates write the new firmware into the slot that isn't running, so a failed
 * download never breaks the unit. At every boot the bootloader picks a slot. Each slot starts
 * with a header, followed by the payload:
 *
 *     typedef struct {
 *         uint32_t magic;   // IMG_MAGIC
 *         uint32_t version; // higher is newer
 *         uint32_t size;    // payload bytes after the header, at least 1
 *         uint32_t crc32;   // crc32_ieee() of the payload
 *         uint32_t flags;   // IMG_CONFIRMED: the application confirmed that it works
 *     } img_hdr_t;
 *
 * A newly installed image is unconfirmed: it's on trial. The bootloader counts boot attempts of
 * each slot (tries[slot], kept in a no-init RAM or a flash record, incremented by the caller
 * after each pick). The application sets IMG_CONFIRMED once it has run correctly. An
 * unconfirmed image that has already been tried MAX_TRIES times without confirming is treated
 * as broken, which rolls the unit back to the other slot.
 *
 *     // True if the slot holds a complete, intact image: the right magic, a size that fits in
 *     // slot_size after the header and is at least 1, and a matching CRC.
 *     bool image_valid(const uint8_t *slot, size_t slot_size);
 *
 *     // Slot to boot (0 = A, 1 = B), or -1 if none. A slot is bootable if it's valid and either
 *     // confirmed or tried fewer than MAX_TRIES times. Of the bootable slots take the higher
 *     // version; on a tie, slot A.
 *     int select_slot(const uint8_t *const slots[2], size_t slot_size, const uint8_t tries[2]);
 *
 * Read the header with memcpy, never by casting the byte pointer to img_hdr_t *: the buffer may
 * not be aligned, and the cast breaks the aliasing rules. crc32_ieee is provided above; 09
 * Protocols and integrity explains how it works.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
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

/* ===================== YOUR CODE ===================== */

bool image_valid(const uint8_t *slot, size_t slot_size) {
    /* TODO */
    (void)slot_size;
    img_hdr_t h;
    memcpy(&h, slot, sizeof h);
    return h.magic == IMG_MAGIC;
}

int select_slot(const uint8_t *const slots[2], size_t slot_size, const uint8_t tries[2]) {
    /* TODO */
    (void)tries;
    return image_valid(slots[0], slot_size) ? 0 : 1;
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

/*
 * HINTS (read one at a time)
 *
 * 1. Check size against slot_size - sizeof(img_hdr_t) before computing the CRC: a corrupted size
 *    would otherwise send the CRC loop past the end of the slot.
 *
 * 2. Compute a "bootable" flag for each slot first, then compare versions only among bootable
 *    slots.
 */
