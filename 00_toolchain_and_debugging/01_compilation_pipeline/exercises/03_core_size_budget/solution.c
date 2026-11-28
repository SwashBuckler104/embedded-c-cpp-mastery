#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "api.h"

static bool in_region(uint32_t addr, uint32_t size, mem_region_t r) {
    /* Overflow-safe: no origin + length that could wrap past 2^32. */
    return addr >= r.origin && addr - r.origin < r.length && size <= r.length - (addr - r.origin);
}

static bool is_data_section(const char *name) {
    return strcmp(name, ".data") == 0 || strncmp(name, ".data.", 6) == 0;
}

bool size_budget(const char *text, mem_region_t flash, mem_region_t ram, budget_t *out) {
    budget_t b = {0};
    bool seen_header = false;
    bool seen_total = false;
    const char *p = text;
    while (*p != '\0' && !seen_total) {
        const char *nl = strchr(p, '\n');
        size_t len = nl != NULL ? (size_t)(nl - p) : strlen(p);
        char line[128];
        if (len >= sizeof line) {
            return false;
        }
        memcpy(line, p, len);
        line[len] = '\0';
        p = nl != NULL ? nl + 1 : p + len;

        if (!seen_header) {
            seen_header = strncmp(line, "section", 7) == 0;
            continue;
        }
        if (strncmp(line, "Total", 5) == 0) {
            seen_total = true;
            continue;
        }
        char name[64];
        unsigned long size = 0, addr = 0;
        char extra;
        if (sscanf(line, "%63s %lu %lu %c", name, &size, &addr, &extra) != 3 ||
            size > UINT32_MAX || addr > UINT32_MAX) {
            return false;
        }
        if (addr == 0) {
            continue; /* not loaded on the target */
        }
        b.sections++;
        uint32_t s = (uint32_t)size, a = (uint32_t)addr;
        if (in_region(a, s, flash)) {
            b.flash_used += s;
        } else if (in_region(a, s, ram)) {
            b.ram_used += s;
            if (is_data_section(name)) {
                b.flash_used += s; /* initial values live in flash (the load image) */
            }
        } else {
            return false; /* allocated outside every region: linker script problem */
        }
    }
    if (!seen_header || !seen_total) {
        return false;
    }
    b.flash_ok = b.flash_used <= flash.length;
    b.ram_ok = b.ram_used <= ram.length;
    *out = b;
    return true;
}
