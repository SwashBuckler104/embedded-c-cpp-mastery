#include <stdint.h>

#include "api.h"

/* Saturating helpers: SIZE_MAX means "overflowed". */
static size_t align4(size_t x) { return (x > SIZE_MAX - 3u) ? SIZE_MAX : ((x + 3u) & ~(size_t)3u); }

static size_t add_sat(size_t a, size_t b) { return (a > SIZE_MAX - b) ? SIZE_MAX : a + b; }

budget_t compute_budget(const image_sizes_t *img, const mem_config_t *cfg) {
    budget_t b;
    const size_t data = align4(img->data);
    b.flash_used = add_sat(add_sat(align4(img->text), align4(img->rodata)), data);
    b.ram_used = add_sat(add_sat(data, align4(img->bss)),
                         add_sat(align4(cfg->stack_size), align4(cfg->heap_size)));
    const bool flash_ok = b.flash_used != SIZE_MAX && b.flash_used <= cfg->flash_size;
    const bool ram_ok = b.ram_used != SIZE_MAX && b.ram_used <= cfg->ram_size;
    b.flash_free = flash_ok ? cfg->flash_size - b.flash_used : 0u;
    b.ram_free = ram_ok ? cfg->ram_size - b.ram_used : 0u;
    b.fits = flash_ok && ram_ok;
    return b;
}
