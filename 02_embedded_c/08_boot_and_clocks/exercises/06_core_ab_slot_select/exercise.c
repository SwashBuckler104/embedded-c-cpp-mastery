#include <string.h>

#include "api.h"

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
