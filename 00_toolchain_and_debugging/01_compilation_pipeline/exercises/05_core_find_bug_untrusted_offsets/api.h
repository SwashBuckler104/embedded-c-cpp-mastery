#ifndef ELF_SECTION_NAME_API_H
#define ELF_SECTION_NAME_API_H
#include <stddef.h>
#include <stdint.h>
const char *elf_section_name(const uint8_t *img, size_t len, uint16_t index);
#endif
