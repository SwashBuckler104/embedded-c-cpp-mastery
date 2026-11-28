#ifndef ELF_HEADER_API_H
#define ELF_HEADER_API_H
#include <stddef.h>
#include <stdint.h>
typedef struct {
    uint16_t type;
    uint16_t machine;
    uint64_t entry;
    uint64_t phoff;
    uint64_t shoff;
    uint16_t phentsize, phnum, shentsize, shnum, shstrndx;
} elf_info_t;
typedef enum { ELF_OK, ELF_TOO_SHORT, ELF_BAD_MAGIC, ELF_NOT_64, ELF_NOT_LE, ELF_BAD_TABLE } elf_status_t;
elf_status_t elf_parse_header(const uint8_t *img, size_t len, elf_info_t *out);
#endif
