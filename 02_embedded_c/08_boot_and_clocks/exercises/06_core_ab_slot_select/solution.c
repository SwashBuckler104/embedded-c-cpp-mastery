#include <string.h>

#include "api.h"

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
