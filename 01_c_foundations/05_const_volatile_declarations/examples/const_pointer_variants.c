/*
 * const_pointer_variants.c - where const sits decides WHAT is read-only
 *
 * Read a declaration right to left, starting at the name:
 *
 *   const uint32_t *p        p is a pointer to a const uint32_t   (the data is locked)
 *   uint32_t const *p        the same thing: const applies to what is on its left,
 *                            or to its right if nothing is on its left
 *   uint32_t *const p        p is a const pointer to uint32_t     (the pointer is locked)
 *   const uint32_t *const p  both are locked
 *
 * The lines marked "does not compile" are commented out. Uncomment one at a
 * time to see what the compiler says.
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g const_pointer_variants.c -o const_pointer_variants && ./const_pointer_variants
 */
#include <stdint.h>
#include <stdio.h>

/* A const parameter is a promise to the caller: this function only reads. */
static uint32_t checksum(const uint8_t *data, uint32_t len) {
    uint32_t sum = 0;
    for (uint32_t i = 0; i < len; i++) {
        sum += data[i];
        /* data[i] = 0;   does not compile: assignment of read-only location */
    }
    return sum;
}

int main(void) {
    printf("--- 1. Pointer to const: the data is read-only through p ---\n");
    uint32_t a = 1;
    uint32_t b = 2;
    const uint32_t *p = &a;
    /* *p = 5;          does not compile: the data is read-only through p */
    p = &b; /* fine: p itself can point somewhere else */
    b = 10; /* fine: b is not const; only the view through p is */
    printf("*p = %u   (p now points at b, which was changed directly)\n", (unsigned)*p);

    printf("\n--- 2. Const pointer: the pointer can't move ---\n");
    uint32_t c = 1;
    uint32_t *const q = &c;
    *q = 5; /* fine: the data is writable */
    /* q = &b;          does not compile: q is read-only */
    printf("c = %u   (written through q)\n", (unsigned)c);

    printf("\n--- 3. Const pointer to const: typical for a table in flash ---\n");
    static const uint8_t kFirmwareId[4] = {'E', 'C', 'C', '1'};
    const uint8_t *const id = kFirmwareId;
    printf("checksum(id, 4) = %u   ('E' + 'C' + 'C' + '1' = 69 + 67 + 67 + 49)\n",
           (unsigned)checksum(id, 4));

    printf("\n--- 4. Adding const is automatic; removing it needs a cast ---\n");
    uint8_t buf[3] = {1, 2, 3};
    /* A uint8_t * converts to const uint8_t * without a cast: a writable buffer
     * can always be read. Going the other way needs a cast, and writing through
     * the result is undefined behaviour if the object was defined const (it may
     * live in flash or in read-only memory). */
    printf("checksum(buf, 3) = %u\n", (unsigned)checksum(buf, 3));
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. Pointer to const: the data is read-only through p ---
 *   *p = 10   (p now points at b, which was changed directly)
 *
 *   --- 2. Const pointer: the pointer can't move ---
 *   c = 5   (written through q)
 *
 *   --- 3. Const pointer to const: typical for a table in flash ---
 *   checksum(id, 4) = 252   ('E' + 'C' + 'C' + '1' = 69 + 67 + 67 + 49)
 *
 *   --- 4. Adding const is automatic; removing it needs a cast ---
 *   checksum(buf, 3) = 6
 */
