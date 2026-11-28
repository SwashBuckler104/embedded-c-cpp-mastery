# 04 · Core · Parse an ELF header

**Type:** implement · **Time:** 30-40 min

Every object file, executable and firmware `.elf` on Linux and in embedded toolchains is ELF.
`readelf -h` decodes the 64-byte header at the start of the file. Here you write that part
yourself, on a byte buffer, the way a bootloader, a flashing tool or a crash-dump analyser
would. The test runs your parser on its **own** executable (`/proc/self/exe`) and on corrupted
copies of it.

```c
typedef struct {
    uint16_t type;       /* e_type: 1 REL (.o), 2 EXEC, 3 DYN (PIE or .so) */
    uint16_t machine;    /* e_machine: 62 x86-64, 183 AArch64, 40 ARM */
    uint64_t entry;      /* e_entry */
    uint64_t phoff;      /* program header table offset */
    uint64_t shoff;      /* section header table offset */
    uint16_t phentsize, phnum, shentsize, shnum, shstrndx;
} elf_info_t;

typedef enum { ELF_OK, ELF_TOO_SHORT, ELF_BAD_MAGIC, ELF_NOT_64, ELF_NOT_LE, ELF_BAD_TABLE } elf_status_t;

elf_status_t elf_parse_header(const uint8_t *img, size_t len, elf_info_t *out);
```

ELF64 header layout (all fields little-endian for `ELFDATA2LSB`):

```
 offset  size  field                 offset  size  field
 0       4     7F 'E' 'L' 'F'        40      8     e_shoff
 4       1     EI_CLASS (2 = 64-bit) 48      4     e_flags
 5       1     EI_DATA (1 = LE)      52      2     e_ehsize
 16      2     e_type                54      2     e_phentsize (56 for ELF64)
 18      2     e_machine             56      2     e_phnum
 20      4     e_version             58      2     e_shentsize (64 for ELF64)
 24      8     e_entry               60      2     e_shnum
 32      8     e_phoff               62      2     e_shstrndx
```

## Rules, in order of checking
1. Fewer than 64 bytes: `ELF_TOO_SHORT`. Wrong magic: `ELF_BAD_MAGIC`. Class isn't 2:
   `ELF_NOT_64`. Data isn't 1: `ELF_NOT_LE`.
2. `ELF_BAD_TABLE` if: `shnum > 0` and `shentsize != 64`; `phnum > 0` and `phentsize != 56`;
   either table doesn't lie completely inside `[0, len)`; or `shnum > 0` and
   `shstrndx >= shnum`. All offset arithmetic must be overflow-safe (the file is untrusted).
3. Fill `*out` only on `ELF_OK`.

## Constraints
- Read fields with byte-wise little-endian loads (or `memcpy` on a little-endian host). Never cast
  `img + 24` to `uint64_t *`: that's misaligned and breaks strict aliasing.
- Don't use `<elf.h>`. The point is to know the layout.

**Expected complexity:** O(1).

<details><summary>Hint 1</summary>

Write `static uint16_t le16(const uint8_t *p)`, `le32` and `le64`, building values from bytes with
shifts. These are the same helpers as in the endianness lesson in module 02.
</details>
<details><summary>Hint 2</summary>

"Table inside the file" without overflow: `off <= len && count * entsize <= len - off`. `count` and
`entsize` are 16-bit, so their product fits easily in 64 bits.
</details>
<details><summary>Hint 3</summary>

Check your work with `readelf -h build/debug/00_toolchain_and_debugging/01_compilation_pipeline/sol_*`:
your fields should match the "Type", "Machine", "Entry point", "Number of section headers" and
"Section header string table index" lines.
</details>
