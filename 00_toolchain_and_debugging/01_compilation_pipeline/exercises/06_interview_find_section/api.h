#ifndef ELF_FIND_SECTION_API_H
#define ELF_FIND_SECTION_API_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
typedef struct {
    uint32_t type;
    uint64_t flags;
    uint64_t addr;
    uint64_t offset;
    uint64_t size;
} elf_section_t;
bool elf_find_section(const uint8_t *img, size_t len, const char *name, elf_section_t *out);
#endif
